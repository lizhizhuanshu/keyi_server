#include "adaptive_blacklisting_service.h"
#include "utils.h"

AdaptiveBlacklistingService::AdaptiveBlacklistingService(ApplicationFirewall* firewall,uint32_t time_window,uint32_t black_list_time)
  : firewall_(firewall),time_window_(time_window),black_list_time_(black_list_time) {
}

AdaptiveBlacklistingService::Context& AdaptiveBlacklistingService::GetContext(const std::string& ip) {
  std::shared_lock lock(mutex_);
  auto it = ip_context_.find(ip);
  lock.unlock();
  if (it == ip_context_.end()) {
    std::unique_lock lock2(mutex_);
    auto it1 = ip_context_.try_emplace(ip);
    if (it1.second) {
      it1.first->second.last_update_time.store(GetNowTime(),std::memory_order_relaxed);
      it1.first->second.score.store(0,std::memory_order_relaxed);
    }
    it = it1.first;
  }
  return it->second;
}

void AdaptiveBlacklistingService::RemoveContext(const std::string& ip) {
  std::unique_lock lock(mutex_);
  ip_context_.erase(ip);
}

void AdaptiveBlacklistingService::TryAddScore(Context& context, uint32_t score) {
  auto old_score = context.score.load(std::memory_order_relaxed);
  while( old_score < 100) {
    if (context.score.compare_exchange_strong(old_score,old_score + score,std::memory_order_relaxed)) {
      break;
    }
  }
}

void AdaptiveBlacklistingService::AddScore(const std::string& ip, uint32_t score) {
  auto& context = GetContext(ip);
  auto now_time = GetNowTime();
  auto last_update_time = context.last_update_time.load(std::memory_order_relaxed);
  if (now_time - last_update_time > time_window_) {
    if(context.last_update_time.compare_exchange_strong(last_update_time,now_time,std::memory_order_relaxed)) {
      context.score.store(0,std::memory_order_relaxed);
    }
  }
  TryAddScore(context,score);
  if (context.score.load(std::memory_order_relaxed) >= 5000) {
    firewall_->AddToBlackList(ip,now_time + black_list_time_);
    RemoveContext(ip);
  }
}

void AdaptiveBlacklistingService::StartAutoCleanExpiredIpTask(uint32_t interval, uint32_t expired_time) {
  assert(interval > 0 && expired_time > time_window_*3);
  assert(timer_id_ == 0);
  expired_time_ = expired_time;
  timer_id_ = drogon::app().getLoop()->runEvery(interval,
    [this]() {
      CleanExpiredContext();
    });
}

void AdaptiveBlacklistingService::StopAutoCleanExpiredIpTask() {
  assert(timer_id_ != 0);
  drogon::app().getLoop()->invalidateTimer(timer_id_);
  timer_id_ = 0;
}

void AdaptiveBlacklistingService::CleanExpiredContext() {
  auto now_time = GetNowTime();
  std::vector<std::string> ips_to_remove;
  {
    std::shared_lock lock(mutex_);
    for (auto& [ip,context]:ip_context_) {
      if (now_time - context.last_update_time.load(std::memory_order_relaxed) > expired_time_) {
        ips_to_remove.push_back(ip);
      }
    }
  }
  std::unique_lock lock(mutex_);
  for (auto& ip:ips_to_remove) {
    ip_context_.erase(ip);
  }
}
