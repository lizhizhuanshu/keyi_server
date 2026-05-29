#include "end_user.h"
#include "utils.h"
#include <bcrypt.h>
#include <mutex>

//TODO 移除EndUser时，User的session count也跟着减少
//web 网络问题后重新登录
EndUser::Result EndUser::Lock(const std::string& session_token,uint32_t project_id,
  const std::string& machine_id,const std::string& password) 
{
  if (project_id_ != project_id) return Result::kProjectIdMismatch;
  if (!active_.load(std::memory_order_relaxed)) return Result::kSuspended;
  return OnLock(session_token,machine_id,password);
}

EndUser::Result EndUser::Tick(const std::string& session_token,const std::string& machine_id) {
  if (!active_.load(std::memory_order_relaxed)) return Result::kSuspended;
  return OnTick(session_token,machine_id);
}

bool EndUser::Unlock(const std::string& session_token,const std::string& machine_id) {
  return OnUnlock(session_token,machine_id);
}

std::string EndUser::PasswordHash(const std::string& password) {
  return bcrypt::generateHash(password);
}

bool WithPassword::VerifyPassword(const std::string& password) {
  return bcrypt::validatePassword(password, password_);
}

bool WithOneSessionLimit::LoginSession(const std::string& session_token,const std::string& machine_id) {
  bool exception = false;
  if (session_locked_.compare_exchange_strong(exception,true,std::memory_order_relaxed)) {
    std::unique_lock lock(mutex_);
    session_token_ = session_token;
    machine_id_ = machine_id;
    return true;
  }
  std::shared_lock lock(mutex_);
  if (machine_id_ != machine_id) {
    return false;
  }
  lock.unlock();
  {
    std::unique_lock lock(mutex_);
    session_token_ = session_token;
  }
  return true;
}

bool WithOneSessionLimit::CheckSession(const std::string& session_token,const std::string& machine_id) {
  std::shared_lock lock(mutex_);
  return session_token_ == session_token && machine_id_ == machine_id;
}

bool WithOneSessionLimit::OverwriteSession(const std::string& session_token,const std::string& machine_id) {
  std::unique_lock lock(mutex_);
  if (session_token_ != session_token || machine_id_ != machine_id) {
    return false;
  }
  session_token_.clear();
  machine_id_.clear();
  bool exception = true;
  return session_locked_.compare_exchange_strong(exception,false,std::memory_order_relaxed);
}

bool WithMultiSessionLimit::TryAddSessionCount() {
  uint16_t count = session_count_.load(std::memory_order_relaxed);
  while (count < session_limit_) {
    if (session_count_.compare_exchange_weak(count,count + 1,std::memory_order_relaxed)) {
      return true;
    }
  }
  return false;
}

bool WithMultiSessionLimit::TrySubSessionCount() {
  uint16_t count = session_count_.load(std::memory_order_relaxed);
  while (count > 0) {
    if (session_count_.compare_exchange_weak(count,count - 1,std::memory_order_relaxed)) {
      return true;
    }
  }
  return false;
}


bool WithMultiSessionLimit::LoginSession(const std::string& session_token,const std::string& machine_id) {
  std::unique_lock lock(mutex_);
  auto it = session_tokens_.emplace(machine_id,session_token);
  if (it.second) {
    if (TryAddSessionCount()) {
      return true;
    }
    session_tokens_.erase(it.first);
    return false;
  }
  if (it.first->second != session_token) {
    it.first->second = session_token;
  }
  return true;
}

bool WithMultiSessionLimit::CheckSession(const std::string& session_token,const std::string& machine_id) {
  std::shared_lock lock(mutex_);
  auto it = session_tokens_.find(machine_id);
  if (it == session_tokens_.end()) {
    return false;
  }
  return it->second == session_token;
}

bool WithMultiSessionLimit::OverwriteSession(const std::string& session_token,const std::string& machine_id) {
  std::unique_lock lock(mutex_);
  auto it = session_tokens_.find(machine_id);
  if (it == session_tokens_.end()) {
    return false;
  }
  if (it->second != session_token) {
    return false;
  }
  session_tokens_.erase(it);
  return TrySubSessionCount();
}

bool WithAmount::FirstLogin() {
  auto amount = amount_.load(std::memory_order_relaxed);
  while (amount > 0) {
    if (amount_.compare_exchange_weak(amount,amount - 1,std::memory_order_relaxed)) {
      return true;
    }
  }
  return false;
}

bool WithTime::NotExpired() {
  auto expired_time = expired_time_.load(std::memory_order_relaxed);
  auto now_time = GetNowTime();
  return now_time < expired_time;
}







