#include "net_authorization_service.h"

#include "keyi_config.h"
#include "result_code.h"
#include "service_manager.h"
#include "user_repository.h"
#include <atomic>
#include <cstdint>
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Exception.h>
#include <trantor/utils/Logger.h>

struct SessionBase {//NOLINT
  std::string token;
  std::string machine_id;
  uint32_t user_id;
  uint32_t account_id;
  uint32_t last_update_time;
  uint32_t online_time;
};


inline static std::string GenerateKey(){
  return GenerateToken(kSessionKeyLength);
}

bool NetAuthorizationService::Session::ResetKey() {
  bool expect = false;
  if (changing_key_.compare_exchange_strong(expect,true,std::memory_order_relaxed,std::memory_order_relaxed)) {
    key_ = GenerateKey();
    changing_key_.store(false,std::memory_order_relaxed);
    return true;
  }
  return false;
}

bool NetAuthorizationService::Session::VerifyKey(const std::string& key) {
  return key_ == key;
}

void NetAuthorizationService::Session::Init(uint32_t user_id,uint32_t account_id,std::string machine_id) {
  user_id_ = user_id;
  account_id_ = account_id;
  machine_id_ = std::move(machine_id);
  auto now_time = GetNowTime();
  start_time_ = now_time;
  last_action_time_.store(now_time,std::memory_order_relaxed);
}

bool NetAuthorizationService::Session::TryAddCount() {
  auto now_time = GetNowTime();
  auto last_action_time = last_action_time_.load(std::memory_order_relaxed);
  auto count = count_.load(std::memory_order_relaxed);
  if (now_time - last_action_time > kSessionCountTimeWindow) {
    if (last_action_time_.compare_exchange_strong(last_action_time,now_time,std::memory_order_relaxed,std::memory_order_relaxed)) {
      count_.store(1,std::memory_order_relaxed);
      return true;
    }
  }else if (count <= 10) {
    count = count_.fetch_add(1,std::memory_order_relaxed)+1;
  }
  return count <= 10;
}


static void SetValue(ValueTable &t,const std::string& key,const Json::Value &value) {
  switch (value.type()) {
  case Json::intValue:
  case Json::uintValue:
    t.SetValue(key,value.asInt64());
    break;
  case Json::realValue:
    t.SetValue(key,value.asDouble());
    break;
  case Json::stringValue:
    t.SetValue(key,value.asString());
    break;
  case Json::booleanValue:
    t.SetValue(key,value.asBool());
    break;
  case Json::nullValue:
    t.DeleteValue(key);
    break;
  case Json::arrayValue:
  case Json::objectValue:
    break;
  }
}

drogon::Task<> NetAuthorizationService::Session::InitCloudComputingId(CloudComputingRepository * cloud_computing_repository,uint32_t cloud_computing_id) {
  if (cloud_computing_id != 0) {
    cloud_computing_id_ = cloud_computing_id;
    auto cloud_computing = co_await cloud_computing_repository->Find(cloud_computing_id);
    if (cloud_computing) {
      Json::Reader reader;
      Json::Value env;
      if (reader.parse(cloud_computing->env,env)) {
        for (auto &iter:env.getMemberNames()) {
          ::SetValue(value_table,iter,env[iter]);
        }
      }
    }
  }
}

static drogon::Task<> IgnoreKeyCard2EndUser(EndUserRepository *end_user_repository,
  uint32_t end_user_id,uint32_t key_card_id)
{
  if (key_card_id != 0) {
    auto r = co_await end_user_repository->IgnoreKeyCard2EndUser(end_user_id,key_card_id);
    if (!r) {
      LOG_ERROR << "Ignore key card 2 end user failed: " << end_user_id << " " << key_card_id;
    }
  }
}

drogon::Task<NetAuthorizationService::LoginResult> NetAuthorizationService::Login(
  std::string secret_id,std::string secret_key,
  uint32_t project_id,
  std::string end_user_name,std::string password,std::string machine_id) 
{
  auto user = co_await user_repository_->FindBySecretId(secret_id,secret_key);
  if (!user) {
    co_return LoginResult{ResultCode::kInvalidSecretIdOrKey};
  }
  uint32_t key_card_id = 0;
  auto end_user = user->FindEndUser(project_id,end_user_name);
  if (!end_user) {
    end_user = co_await end_user_repository_->FindByUserName(end_user_name,project_id,user->get_id());
    if (!end_user) {
      if (password.empty()) {
        end_user = co_await end_user_repository_->CreateFromKeyCard(end_user_name,project_id,user->get_id(),key_card_id);
      }
      if (!end_user) {
        co_return LoginResult{ResultCode::kInvalidAccountOrPassword};
      }
    }
    user->TryCacheEndUser(end_user);
  }
  if (end_user->get_project_id() != project_id) {
    co_await IgnoreKeyCard2EndUser(end_user_repository_,end_user->get_id(),key_card_id);  
    co_return LoginResult{ResultCode::kInvalidProject};
  }
  auto project = co_await project_repository_->FindProjectById(
    project_id,user->get_id());
  if (!project) {
    co_await IgnoreKeyCard2EndUser(end_user_repository_,end_user->get_id(),key_card_id);  
    co_return LoginResult{ResultCode::kInvalidProject};
  }

  auto& session = NewSession();
  auto r = user->EndUserLogin(end_user,session.get_token(),project_id,machine_id,password);
  if (r != ResultCode::kSuccess) {
    session.CleanLastActionTime();
    co_await IgnoreKeyCard2EndUser(end_user_repository_,end_user->get_id(),key_card_id);  
    co_return LoginResult{r};
  }
  if (!session.ResetKey()) {
    co_await IgnoreKeyCard2EndUser(end_user_repository_,end_user->get_id(),key_card_id);  
    co_return LoginResult{ResultCode::kTooManyRequests};
  }
  session.Init(user->get_id(),end_user->get_id(),machine_id);
  auto cloud_computing_id = project->get_cloud_computing_id();
  if (cloud_computing_id != 0) {
    co_await session.InitCloudComputingId(cloud_computing_repository_,cloud_computing_id);
  }
  if (end_user->get_charge_type() == ChargeType::kCount) {
    auto r = co_await end_user_repository_->SubCount(end_user->get_id());
    if (!r) {
      LOG_ERROR << "Update amount or time failed: " << end_user->get_id();
      co_await IgnoreKeyCard2EndUser(end_user_repository_,end_user->get_id(),key_card_id);  
      co_return LoginResult{ResultCode::kInvalidAccountOrPassword};
    }
  }
  auto charge_type = end_user->get_charge_type();
  auto balance =  end_user->get_amount_or_time();
  if (charge_type == ChargeType::kTime) {
    auto now_time = GetNowTime();
    if (now_time > balance) {
      balance = 0;
    } else {
      balance -= now_time;
    }
  }
  co_return LoginResult{
    ResultCode::kSuccess,
    session.get_token(),
    session.get_key(),
    project->get_notice(),
    project->get_data(),
    balance,
    charge_type
  };
}

NetAuthorizationService::Session& NetAuthorizationService::NewSession() {
  auto id = session_id_count_.fetch_add(1, std::memory_order_relaxed);
  std::string token_id = ToHexString<uint32_t>(id);
  std::string token = GenerateToken(kSessionTokenLength-8,1)+token_id;
  std::unique_lock lock(session_mutex_);
  while (true) {
    auto it = sessions_.try_emplace(token);
    if (it.second) {
      it.first->second.InitToken(token);
      return it.first->second;
    }
    token = GenerateToken(kSessionTokenLength-8,1)+token_id;
  }
}

ResultCode NetAuthorizationService::Tick(
  const std::string &secret_id,std::string &secret_key,
  const std::string &token,std::string &key) 
{
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(token);
  if (it == sessions_.end()) {
    LOG_TRACE << "Invalid session token: " << token;
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  if (!session.VerifyKey(key)) {
    LOG_TRACE << "Invalid session key: " << key;
    return ResultCode::kInvalidSessionTokenOrKey;
  }

  if(!session.TryAddCount()) {
    return ResultCode::kTooManyRequests;
  } 
  auto user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    LOG_TRACE << "Invalid user id: " << session.get_user_id();
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  if (!user->VerifySecret(secret_id,secret_key)) {
    LOG_TRACE << "Invalid secret id or key: " << secret_id << " " << secret_key;
    return ResultCode::kInvalidSessionTokenOrKey;
  }

  auto r = user->EndUserTick(session.get_account_id(),session.get_token(),session.get_machine_id());
  if (r == ResultCode::kSuccess) {
    session.ResetKey();
    key = session.get_key();
  }
  return r;
}

static std::string GetDate(uint32_t time) {
  std::time_t t = time;
  std::tm* local_time = std::localtime(&t);
  char buffer[11];
  strftime(buffer,sizeof(buffer),"%Y-%m-%d",local_time);
  return std::string(buffer);
}

void UpdateOnlineTime(const drogon::orm::DbClientPtr &db,uint32_t account_id, uint32_t online_time,const std::string& date ) {
  db->execSqlAsync(
    "INSERT INTO daily_online_time (account_id,record_date,online_time) VALUES (?,?,?) "
    "ON DUPLICATE KEY UPDATE online_time = online_time + ?",
    [online_time](const drogon::orm::Result &r) {
      LOG_TRACE << "Update online time: " << r.affectedRows() << " " << online_time;
    },
    [](const drogon::orm::DrogonDbException & error){
      LOG_ERROR << "Update online time failed: " << error.base().what();
    },
    account_id,
    date,
    online_time,
    online_time
  );
}


ResultCode NetAuthorizationService::Logout(const std::string &secret_id,std::string &secret_key,
  const std::string &token,const std::string &key) {
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(token);
  if (it == sessions_.end()) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  if (!session.VerifyKey(key)) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  auto user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }

  if(!user->VerifySecret(secret_id,secret_key)) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  auto r = user->EndUserLogout(session.get_account_id(),session.get_token(),session.get_machine_id());
  if (r == ResultCode::kSuccess) {
    {
      std::unique_lock lock(session_mutex_);
      sessions_.erase(token);
    }
    auto now_time = GetNowTime();
    auto start_time = session.get_start_time();
    if (start_time >0 && now_time - start_time > 10) {
      auto db = drogon::app().getFastDbClient();
      UpdateOnlineTime(db,session.get_account_id(),now_time-start_time,GetDate(now_time));
    }
  }
  return r;
}

struct OnlineTime {
  uint32_t account_id;
  uint32_t online_time;
};


void NetAuthorizationService::RecordAndResetAllOnlineTime(const std::string& date) {
  std::vector<OnlineTime> online_times;
  uint32_t now_time = GetNowTime();
  {
    uint32_t online_time  = 0;
    uint32_t start_time = 0;
    std::shared_lock lock(session_mutex_);
    for (auto &session:sessions_) {
      start_time = session.second.reset_start_time(now_time);
      online_time = now_time - start_time;
      if(start_time > 0 && online_time > 10) {
        auto & base = online_times.emplace_back();
        base.online_time = online_time;
        base.account_id = session.second.get_account_id();
      }
    }
  }
  auto db = drogon::app().getFastDbClient();
  for (auto &online_time:online_times) {
    UpdateOnlineTime(db,online_time.account_id,online_time.online_time,date);
  }
}

// 计算到下一个 0 点的时间差（秒）
int secondsUntilMidnight(uint32_t now) {
    std::time_t now_time = now;
    std::tm *ltm = std::localtime(&now_time);
    // 计算今天午夜的时间戳
    ltm->tm_hour = 0;
    ltm->tm_min = 0;
    ltm->tm_sec = 5;
    std::time_t midnight = std::mktime(ltm) + static_cast<time_t>(24 * 60 * 60);
    return static_cast<int>(midnight - now_time);
}

void NetAuthorizationService::StartAutoUpdateOnlineTimeTask() {
  assert(update_online_time_timer_id_ == 0);
  auto now_time = GetNowTime();
  update_online_time_timer_id_ = drogon::app().getLoop()->runAfter(secondsUntilMidnight(now_time),
    [this]() {
      RecordAndResetAllOnlineTimeLoop();
    });
}

void NetAuthorizationService::RecordAndResetAllOnlineTimeLoop() {
  auto now_time = GetNowTime();
  auto date_before = GetDate(now_time - 60*5);
  RecordAndResetAllOnlineTime(date_before);
  update_online_time_timer_id_ = drogon::app().getLoop()->runAfter(secondsUntilMidnight(now_time),
    [this]() {
      RecordAndResetAllOnlineTimeLoop();
    });
}

void NetAuthorizationService::StopAutoUpdateOnlineTimeTask() {
  assert(update_online_time_timer_id_ != 0);
  drogon::app().getLoop()->invalidateTimer(update_online_time_timer_id_);
  update_online_time_timer_id_ = 0;
}

void NetAuthorizationService::CleanExpiredSession() {
  auto now = GetNowTime();
  std::vector<SessionBase> sessions;
  {
    uint32_t last_action_time  = 0;
    std::shared_lock lock(session_mutex_);
    for (auto &session:sessions_) {
      last_action_time = session.second.get_last_action_time();
      if(now - last_action_time > kSessionExpiredTime+kSessionCountTimeWindow) {
        auto & base = sessions.emplace_back();
        base.last_update_time = last_action_time;
        base.token = session.second.get_token();
        base.user_id = session.second.get_user_id();
        base.account_id = session.second.get_account_id();
        base.machine_id = session.second.get_machine_id();
        base.online_time = session.second.get_start_time()>0 ? now - session.second.get_start_time() : 0;
      }
    }
  }
  auto db = drogon::app().getFastDbClient();
  auto date = GetDate(now);
  UserPtr user;
  for (auto &session:sessions) {
    if(session.last_update_time > 0) {
      user = user_repository_->FindByIdOnCache(session.user_id);
      if (user 
        && user->EndUserLogout(session.account_id,session.token,session.machine_id) == ResultCode::kSuccess
        && session.online_time > 10) {
        UpdateOnlineTime(db,session.account_id,session.online_time,date);
      }
    }
  }
  std::unique_lock lock(session_mutex_);
  for (auto &session:sessions) {
    sessions_.erase(session.token);
  }
}

void NetAuthorizationService::StartAutoCleanSessionTask(uint32_t interval,uint32_t expired_time) {
  assert(interval > 0 && expired_time > 0);
  assert(clean_session_timer_id_ == 0);
  expired_time_ = expired_time;
  clean_session_timer_id_ = drogon::app().getLoop()->runEvery(interval,
    [this]() {
      CleanExpiredSession();
    });
}

void NetAuthorizationService::StopAutoCleanSessionTask() {
  assert(clean_session_timer_id_ != 0);
  drogon::app().getLoop()->invalidateTimer(clean_session_timer_id_);
  clean_session_timer_id_ = 0;
}



ResultCode NetAuthorizationService::GetValue(const std::string &secret_id,std::string &secret_key,
  const std::string &token,
  const Json::Value &keys,Json::Value &out)
{
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(token);
  if (it == sessions_.end()) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  UserPtr user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  if(!user->VerifySecret(secret_id,secret_key)) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  
  ValueTable::Value value;
  std::string str_key;
  for (auto &key:keys) {
    if (key.isString()) {
      str_key = key.asString();
      if (session.get_value_table().GetValue(key.asString(),value)) {
        switch (static_cast<ValueTable::ValueType>(value.index())) {
          case ValueTable::ValueType::kNull:
            out.append(Json::nullValue);
            break;
          case ValueTable::ValueType::kBoolean:
            out.append(std::get<bool>(value));
            break;
          case ValueTable::ValueType::kInt:
            out.append(std::get<int64_t>(value));
            break;
          case ValueTable::ValueType::kDouble:
            out.append(std::get<double>(value));
            break;
          case ValueTable::ValueType::kString:
            out.append(std::get<std::string>(value));
            break;
        }
      } else {
        out.append(Json::nullValue);
      }
    } else {
      out.append(Json::nullValue);
    }
  }
  return ResultCode::kSuccess;
}

ResultCode NetAuthorizationService::SetValue(const std::string &secret_id,std::string &secret_key,
  const std::string &token,
  const Json::Value &values)
{
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(token);
  if (it == sessions_.end()) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  UserPtr user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  if(!user->VerifySecret(secret_id,secret_key)) {
    return ResultCode::kInvalidSessionTokenOrKey;
  }
  //遍历values的key，value，设置到session的value_table中
  Json::Value v;
  for (auto &key:values.getMemberNames()) {
    v = values[key];
    switch (v.type()) {
      case Json::nullValue:
        session.get_value_table().DeleteValue(key);
        break;
      case Json::booleanValue:
        session.get_value_table() .SetValue(key,v.asBool());
        break;
      case Json::intValue:
      case Json::uintValue:
        session.get_value_table().SetValue(key,v.asInt64());
        break;
      case Json::realValue:
        session.get_value_table().SetValue(key,v.asDouble());
        break;
      case Json::stringValue:
        session.get_value_table().SetValue(key,v.asString());
        break;
      case Json::arrayValue:
      case Json::objectValue:
        break;
    }
  }
  return ResultCode::kSuccess;
}


drogon::Task<ResultCode> NetAuthorizationService::CallFunction(
  const std::string &secret_id,std::string &secret_key,
  const std::string &session_token,const std::string &method_name,const Json::Value &args,Json::Value &ret)
{
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(session_token);
  if (it == sessions_.end()) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  UserPtr user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  if(!user->VerifySecret(secret_id,secret_key)) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  if (session.get_cloud_computing_id() == 0) {
    LOG_TRACE << "cloud computing id is 0";
    co_return ResultCode::kInvalidCloudFunction;
  }
  auto cloud_function = user->LockCloudFunction(session.get_cloud_computing_id());
  CloudFunction::Result r = CloudFunction::Result::kSuccess;
  bool new_cloud_function = false;
  if (!cloud_function) {
    auto cloud_computing   = co_await cloud_computing_repository_->Find(session.get_cloud_computing_id());
    if (!cloud_computing) {
      LOG_TRACE << "cloud computing not found: " << session.get_cloud_computing_id();
      co_return ResultCode::kInvalidCloudFunction;
    }
    cloud_function = cloud_function_factory_->Create();
    bool result = cloud_function->AddCloudFunction(cloud_computing->id,cloud_computing->code);
    if (!result) {
      LOG_TRACE << "add cloud function failed: " << cloud_computing->id;
      co_return ResultCode::kInvalidCloudFunction;
    }
    new_cloud_function = true;
  } 
  r = cloud_function->Call(session.get_cloud_computing_id(),method_name,session.get_value_table(),args,ret);
  if(new_cloud_function){
    user->AddCloudFunction(cloud_function);
  }else{
    user->UnlockCloudFunction(cloud_function);
  }

  if (r != CloudFunction::Result::kSuccess) {
    LOG_ERROR<< "call cloud function result: "<< CloudFunction::ResultToString(r)<<" error message: " << ret.asCString();
    co_return ResultCode::kCallException;
  }
  co_return ResultCode::kSuccess;
}


drogon::Task<ResultCode> NetAuthorizationService::GetExtraData(const std::string &secret_id,const std::string &secret_key,
  const std::string &session_token,std::string &extra_data) {
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(session_token);
  if (it == sessions_.end()) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  UserPtr user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  if(!user->VerifySecret(secret_id,secret_key)) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT extra_data FROM account WHERE id = ?",session.get_account_id());
  if (result.size() == 0) {
    co_return ResultCode::kInvalidAccountOrPassword;
  }
  extra_data = result[0][0].as<std::string>();
  co_return ResultCode::kSuccess;
}

drogon::Task<ResultCode> NetAuthorizationService::SetExtraData(const std::string &secret_id,const std::string &secret_key,
  const std::string &session_token,const std::string &extra_data) {
  std::shared_lock lock(session_mutex_);
  auto it = sessions_.find(session_token);
  if (it == sessions_.end()) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  lock.unlock();
  auto& session = it->second;
  UserPtr user = user_repository_->FindByIdOnCache(session.get_user_id());
  if (!user) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  if(!user->VerifySecret(secret_id,secret_key)) {
    co_return ResultCode::kInvalidSessionTokenOrKey;
  }
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "UPDATE account SET extra_data = ? WHERE id = ?",extra_data,session.get_account_id());
  if (result.affectedRows() == 0) {
    co_return ResultCode::kInvalidAccountOrPassword;
  }
  co_return ResultCode::kSuccess;
}
