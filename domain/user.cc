#include "user.h"


#include <atomic>
#include <cstdint>
#include <sys/types.h>
#include <utility>

#include <bcrypt.h>


User::User(uint32_t id,Role role,
          std::string email,
          std::string password, 
          std::string nickname,
          std::string secret_id,std::string secret_key,
          uint32_t coin,
          uint16_t session_limit,
          uint32_t vip_expired_at)
    : id_(id),
    role_(role),
    nickname_(std::move(nickname)),
    email_(std::move(email)),
    password_hash_(std::move(password)), 
    secret_id_(std::move(secret_id)), 
    secret_key_(std::move(secret_key)), 
    coin_(coin),
    base_session_limit_(session_limit),
    vip_expired_at_(vip_expired_at)
{
} 

void User::ChangePassword(const std::string &password){
  std::unique_lock lock(mutex_);
  password_hash_ = bcrypt::generateHash(password);
}

bool User::VerifyPassword(const std::string &password) {
  std::shared_lock lock(mutex_);
  return bcrypt::validatePassword(password, password_hash_);
}

bool User::VerifySecret(const std::string &secret_id,const std::string &secret_key) {
  std::shared_lock lock(mutex_);
  return secret_id_ == secret_id && secret_key_ == secret_key;
}

void User::ClearSessionCount() {
  today_session_count_.store(0,std::memory_order_relaxed);
}


const std::string &User::get_password_hash(){
  std::shared_lock lock(mutex_);
  return password_hash_;
}

uint16_t User::get_now_session_count() {
  std::shared_lock lock(end_user_mutex_);
  uint16_t count = 0;
  for(auto &item : end_users_){
    count += item.second->get_session_count();
  }
  return count;
}

inline static ResultCode GetResultCode(EndUser::Result r) {
  switch (r) {
  case EndUser::Result::kProjectIdMismatch:
    return ResultCode::kInvalidProject;
  case EndUser::Result::kSessionLimit:
    return ResultCode::kTooManyDevice;
  case EndUser::Result::kSuspended:
    return ResultCode::kAccountSuspended;
  case EndUser::Result::kPasswordError:
    return ResultCode::kInvalidAccountOrPassword;
  case EndUser::Result::kAmountNotEnough:
    return ResultCode::kAccountBalanceNotEnough;
  case EndUser::Result::kSuccess:
  case EndUser::Result::kTopLogin:
    return ResultCode::kSuccess;
  default:
    assert(false);
  }
  return ResultCode::kUnknownError;
}

ResultCode User::EndUserLogin(const EndUserPtr &account,const std::string &session_token,
    uint32_t project_id,const std::string &machine_id,const std::string &password){
  assert(account->get_owner() == id_);
  auto result = account->Lock(session_token,project_id,machine_id,password);
  if(result == EndUser::Result::kSuccess) {
    if (get_session_limit()>get_now_session_count()) {
      NotifySessionCountChanged(account);
      return ResultCode::kSuccess;
    }
    account->Unlock(session_token,machine_id);
    return ResultCode::kSessionLimit;
  }
  if (result == EndUser::Result::kTopLogin) {
    return ResultCode::kSuccess;
  }
  return GetResultCode(result);
}

ResultCode User::EndUserTick(uint32_t account_id,const std::string &session_token,
    const std::string &machine_id){
  auto account = FindEndUser(account_id);
  if(!account) {
    return ResultCode::kInvalidAccountOrPassword;
  }
  auto result = account->Tick(session_token,machine_id);
  if(result == EndUser::Result::kSuccess) {
    return ResultCode::kSuccess;
  }
  if(result == EndUser::Result::kAmountNotEnough || result == EndUser::Result::kSuspended) {
    EndUserLogout(account_id,session_token,machine_id);
  }
  return GetResultCode(result);
}

ResultCode User::EndUserLogout(uint32_t account_id,const std::string &session_token,
    const std::string &machine_id){
  auto account = FindEndUser(account_id);
  if(!account) {
    return ResultCode::kInvalidAccountOrPassword;
  }
    auto result = account->Unlock(session_token,machine_id);
  if(result){
    if(account->get_session_count() == 0) {
      TryRemoveEndUserOnCache(account_id);
    }
    NotifySessionCountChanged(account);
    return ResultCode::kSuccess;
  }
  return ResultCode::kInvalidSessionTokenOrKey;
}

EndUserPtr User::FindEndUser(uint32_t account_id){
  std::shared_lock lock(end_user_mutex_);
  return RawFindEndUser(account_id);
}

void User::AddObserver(const ObserverPtr &observer){
  std::unique_lock lock(observer_mutex_);
  observers_.emplace_back(observer);
}

void User::RemoveObserver(const ObserverPtr &observer){
  std::unique_lock lock(observer_mutex_);
  auto iter = std::find_if(observers_.begin(),observers_.end(),[&observer](const ObserverWeakPtr &weak_ptr){
    return !weak_ptr.expired() && weak_ptr.lock() == observer;
  });
  if(iter != observers_.end()){
    observers_.erase(iter);
  }
}

void User::NotifySessionCountChanged(const EndUserPtr &account){
  std::shared_lock lock(observer_mutex_);
  auto iter = observers_.begin();
  std::vector<decltype(observers_)::iterator> expired_iter;
  while(iter != observers_.end()){
    auto ptr = iter->lock();
    if(ptr){
      ptr->OnSessionCountChanged(account);
    } else {
      expired_iter.emplace_back(iter);
    }
    ++iter;
  }
  if(!expired_iter.empty()){
    lock.unlock();
    std::unique_lock lock2(observer_mutex_);
    for(auto &iter : expired_iter){
      observers_.erase(iter);
    }
  }
}


void User::TryRemoveEndUserOnCache(uint32_t end_user_id){
  std::unique_lock lock(end_user_mutex_);
  auto it = end_users_.find(end_user_id);
  if(it != end_users_.end()) {
    end_user_username2id_.erase(EndUsesrIndex(it->second->get_project_id(),it->second->get_username()));
    end_users_.erase(it);
  }
}

Json::Value User::GetDeviceCountWithEndUser(){
  Json::Value value(Json::arrayValue);
  std::shared_lock lock(end_user_mutex_);
  for(auto &item : end_users_){
    Json::Value card(Json::objectValue);
    card["id"] = item.first;
    card["count"] = item.second->get_session_count();
    value.append(card);
  }
  return value;
}

void User::TryCacheEndUser(EndUserPtr &account){
  std::unique_lock lock(end_user_mutex_);
  auto it = end_users_.emplace(account->get_id(),account);
  if(!it.second) {
    account = it.first->second;
  }
  end_user_username2id_.emplace(
    EndUsesrIndex(account->get_project_id(),account->get_username()),
    account->get_id()
  );
  end_users_.emplace(account->get_id(),account);
}

EndUserPtr User::FindEndUser(uint32_t project_id,const std::string &username){
  std::shared_lock lock(end_user_mutex_);
  auto it = end_user_username2id_.find(EndUsesrIndex(project_id,username));
  if(it == end_user_username2id_.end()) {
    return nullptr;
  }
  return RawFindEndUser(it->second);
}

EndUserPtr User::RawFindEndUser(uint32_t account_id){
  auto it = end_users_.find(account_id);
  return it == end_users_.end() ? nullptr : it->second;
}

CloudFunctionPtr User::LockCloudFunction(uint32_t cloud_computing_id){
  std::shared_lock lock(cloud_function_mutex_);
  auto it = std::find_if(cloud_functions_.begin(),cloud_functions_.end(),
    [&cloud_computing_id](CloudFunctionInfo &info){
      if (info.TryLock()) {
        if(info.GetCloudFunction()->HasCloudFunctionOrSpace(cloud_computing_id)) {
          return true;
        }
        info.Unlock();
      }
      return false;
    });
  if(it != cloud_functions_.end()) {
    return it->GetCloudFunction();
  }
  return nullptr;
}

void User::UnlockCloudFunction(const CloudFunctionPtr &cloud_function){
  std::shared_lock lock(cloud_function_mutex_);
  auto it = std::find_if(cloud_functions_.begin(),cloud_functions_.end(),
    [&cloud_function](CloudFunctionInfo &info){
      return info.GetCloudFunction() == cloud_function;
    });
  if(it != cloud_functions_.end()) {
    it->Unlock();
  }
}

void User::AddCloudFunction(CloudFunctionPtr cloud_function){
  std::unique_lock lock(cloud_function_mutex_);
  cloud_functions_.emplace_back(std::move(cloud_function));
}

void User::CloudFunctionChanged(uint32_t cloud_computing_id){
  std::shared_lock lock(cloud_function_mutex_);
  auto begin = cloud_functions_.begin();
  while(begin != cloud_functions_.end()) {
    if(begin->GetCloudFunction()->HasCloudFunction(cloud_computing_id)) {
      begin = cloud_functions_.erase(begin);
    } else {
      ++begin;
    }
  }
}

void User::RawRemoveEndUser(uint32_t account_id){
  auto it = end_users_.find(account_id);
  if (it != end_users_.end()) {
    auto account = it->second;
    end_user_username2id_.erase(EndUsesrIndex(it->second->get_project_id(),it->second->get_username()));
    end_users_.erase(it);
    account->ClearSessionCount();
  }
}

void User::RemoveEndUser(uint32_t account_id){
  std::unique_lock lock(end_user_mutex_);
  RawRemoveEndUser(account_id);
}

void User::RemoveEndUser(uint32_t project_id,const std::string &username){
  std::unique_lock lock(end_user_mutex_);
  auto it = end_user_username2id_.find(EndUsesrIndex(project_id,username));
  if (it != end_user_username2id_.end()) {
    RawRemoveEndUser(it->second);
  }
}

bool User::HasObserver(){
  std::shared_lock lock(observer_mutex_);
  return !observers_.empty();
}

bool User::HasEndUser(){
  std::shared_lock lock(end_user_mutex_);
  return !end_users_.empty();
}