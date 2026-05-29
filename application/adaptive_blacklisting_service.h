#pragma once

#include "application_firewail.h"
#include <atomic>
#include <shared_mutex>
#include <string>
#include <unordered_map>
class AdaptiveBlacklistingService{
  struct Context {
    std::atomic_uint16_t score;
    std::atomic_uint32_t last_update_time;
  };
 public:
  explicit AdaptiveBlacklistingService(ApplicationFirewall* firewall,uint32_t time_window,uint32_t black_list_time);
  void AddScore(const std::string& ip, uint32_t score);
  void StartAutoCleanExpiredIpTask(uint32_t interval, uint32_t expired_time);
  void StopAutoCleanExpiredIpTask();
 private:
  Context& GetContext(const std::string& ip);
  void RemoveContext(const std::string& ip);
  static void TryAddScore(Context& context, uint32_t score);
  void CleanExpiredContext();
  ApplicationFirewall* firewall_;
  uint32_t time_window_;
  uint32_t black_list_time_;
  std::unordered_map<std::string, Context> ip_context_;
  std::shared_mutex mutex_;
  uint32_t timer_id_ = 0;
  uint32_t expired_time_ = 0;
};