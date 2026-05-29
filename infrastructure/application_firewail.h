#pragma once

#include <shared_mutex>
#include <string>
#include <trantor/net/EventLoop.h>
#include <unordered_map>
#include <unordered_set>

class ApplicationFirewall {

  struct Context {
    uint32_t expires_at;
  };
 public:
  bool IsAllowed(const std::string& ip);
  void AddToWhiteList(const std::string& ip);
  void RemoveFromWhiteList(const std::string& ip);
  void AddToBlackList(const std::string& ip,uint32_t expires_at = -1);
  void RemoveFromBlackList(const std::string& ip);
  void StartAutoCleanExpiredIpTask(uint32_t interval);
  void StopAutoCleanExpiredIpTask();
 private:
  void cleanExpired();
  std::unordered_set<std::string> white_list_;
  std::unordered_map<std::string, Context> black_list_;
  std::shared_mutex white_mutex_;
  std::shared_mutex black_mutex_;
  trantor::TimerId timer_id_ = 0;
};