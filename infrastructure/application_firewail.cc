#include "application_firewail.h"
#include "utils.h"
#include <mutex>
#include <shared_mutex>

bool ApplicationFirewall::IsAllowed(const std::string& ip) {
  std::shared_lock lock(black_mutex_);
  return black_list_.find(ip) == black_list_.end();
}

void ApplicationFirewall::AddToWhiteList(const std::string& ip) {
  std::unique_lock lock(white_mutex_);
  white_list_.insert(ip);
}

void ApplicationFirewall::RemoveFromWhiteList(const std::string& ip) {
  std::unique_lock lock(white_mutex_);
  white_list_.erase(ip);
}

void ApplicationFirewall::AddToBlackList(const std::string& ip, uint32_t expires_at) {
  {
    std::shared_lock lock(white_mutex_);
    if(white_list_.find(ip) != white_list_.end()){
      return;
    }
  }
  std::unique_lock lock(black_mutex_);
  auto it = black_list_.try_emplace(ip);
  if (it.second) {
    it.first->second.expires_at = expires_at;
  } else {
    it.first->second.expires_at = std::max(it.first->second.expires_at, expires_at);
  }
}

void ApplicationFirewall::RemoveFromBlackList(const std::string& ip) {
  std::unique_lock lock(black_mutex_);
  black_list_.erase(ip);
}

void ApplicationFirewall::cleanExpired(){
  auto now = GetNowTime();
  std::unique_lock lock(black_mutex_);
  for (auto it = black_list_.begin(); it != black_list_.end();) {
    if (it->second.expires_at < now) {
      it = black_list_.erase(it);
    } else {
      ++it;
    }
  }
}

void ApplicationFirewall::StartAutoCleanExpiredIpTask(uint32_t interval){
  assert(timer_id_ == 0);
  timer_id_ = drogon::app().getLoop()->runEvery(interval, [this](){
    cleanExpired();
  });
}

void ApplicationFirewall::StopAutoCleanExpiredIpTask(){
  assert(timer_id_ != 0);
  drogon::app().getLoop()->invalidateTimer(timer_id_);
  timer_id_ = 0;
}
