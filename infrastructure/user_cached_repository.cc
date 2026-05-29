#include "user_cached_repository.h"


drogon::Task<UserPtr> UserCachedRepository::FindById(uint32_t id) {
  auto user = RawFindById(id);
  if (user) {
    co_return user;
  }
  user = co_await repository_.FindById(id);
  if (user) {
    TryInsert(user);
  }
  co_return user;
}

void UserCachedRepository::AsyncFindById(uint32_t id,std::function<void(UserPtr)> callback){
  auto user = RawFindById(id);
  if (user) {
    callback(user);
  }else{
    repository_.AsyncFindById(id,std::move(callback));
  }
}

UserPtr UserCachedRepository::FindByIdOnCache(uint32_t id){
  std::shared_lock lock(mutex_);
  auto it = user_map_.find(id);
  if (it == user_map_.end()) {
    return nullptr;
  }
  return it->second.user;
}

void UserCachedRepository::TryInsert(UserPtr& user){
  auto id = user->get_id();
  std::unique_lock lock(mutex_);
  auto r = user_map_.try_emplace(id);
  if(!r.second) {
    user = r.first->second.user;
  } else {
    r.first->second.user = user;
    r.first->second.last_active_time.store(GetNowTime(),std::memory_order_relaxed);
    secret_id_map_.emplace(user->get_secret_id(),id);
    email_map_.emplace(user->get_email(),id);
  }
}

drogon::Task<UserPtr> UserCachedRepository::FindBySecretId(const std::string& secret_id,const std::string& secret_key){
  auto id = RawFindBySecretId(secret_id,secret_key);
  if (id) {
    co_return id;
  }
  auto user = co_await repository_.FindBySecretId(secret_id,secret_key);
  if (user) {
    TryInsert(user);
  }
  co_return user;
}

drogon::Task<UserPtr> UserCachedRepository::FindByEmail(const std::string& email){
  auto id = RawFindByEmail(email);
  if (id) {
    co_return id;
  }
  auto user = co_await repository_.FindByEmail(email);
  if (user) {
    TryInsert(user);
  }
  co_return user;
} 

UserPtr UserCachedRepository::RawFindBySecretId(const std::string& secret_id,const std::string& secret_key){
  std::shared_lock lock(mutex_);
  auto id = secret_id_map_.find(secret_id);
  if (id == secret_id_map_.end()) {
    return nullptr;
  }
  auto user = RawFindById(id->second);
  if (user && user->get_secret_key() == secret_key) {
    return user;
  }
  return nullptr;
}

UserPtr UserCachedRepository::RawFindByEmail(const std::string& email){
  std::shared_lock lock(mutex_);
  auto id = email_map_.find(email);
  if (id == email_map_.end()) {
    return nullptr;
  }
  return RawFindById(id->second);
}



void UserCachedRepository::CleanExpiredUserCache(){
  auto now_time = GetNowTime();
  std::unique_lock lock(mutex_);
  for (auto it = user_map_.begin(); it != user_map_.end();) {
    if (now_time - it->second.last_active_time.load(std::memory_order_relaxed) > expired_time_
      && !it->second.user->HasObserver()
      && !it->second.user->HasEndUser()) {
      LOG_TRACE<< "clean expired user cache "<<it->second.user->get_email();
      secret_id_map_.erase(it->second.user->get_secret_id());
      email_map_.erase(it->second.user->get_email());
      it = user_map_.erase(it);
    } else {
      ++it;
    }
  }
}

UserPtr UserCachedRepository::RawFindById(uint32_t id){
  auto it = user_map_.find(id);
  if (it == user_map_.end()) {
    return nullptr;
  }
  it->second.last_active_time.store(GetNowTime(),std::memory_order_relaxed);
  return it->second.user;
}

drogon::Task<int> UserCachedRepository::InsertUser(std::string email,std::string password,
                                std::string nickname,
                                std::string secret_id,
                                std::string secret_key,
                                User::Role role){
  return repository_.InsertUser(email,password,nickname,secret_id,secret_key,role);
}

drogon::Task<bool> UserCachedRepository::Remove(uint32_t id){
  auto r = co_await repository_.Remove(id);
  if (r) {
    std::unique_lock lock(mutex_);
    auto it = user_map_.find(id);
    if (it != user_map_.end()) {
      secret_id_map_.erase(it->second.user->get_secret_id());
      email_map_.erase(it->second.user->get_email());
      user_map_.erase(it);
    }
  }
  co_return r;
}

drogon::Task<bool> UserCachedRepository::HasUser(const std::string &email){
  return repository_.HasUser(email);
}

drogon::Task<bool> UserCachedRepository::UpdatePassword(const std::string &email,const std::string &password){
  return repository_.UpdatePassword(email,password);
}

drogon::Task<bool> UserCachedRepository::Save(UserPtr user){
  return repository_.Save(user);
}

void UserCachedRepository::StartAutoCleanCacheTask(uint32_t clean_interval_time,uint32_t expired_time){
  assert(timer_id_ == 0);
  expired_time_ = expired_time;
  timer_id_ = drogon::app().getLoop()->runEvery(
    clean_interval_time,
    [this] { CleanExpiredUserCache(); });
}

void UserCachedRepository::StopAutoCleanCacheTask(){
  if (timer_id_ != 0) {
    drogon::app().getLoop()->invalidateTimer(timer_id_);
    timer_id_ = 0;
  }
}
