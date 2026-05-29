#pragma once

#include <atomic>
#include <shared_mutex>
#include <string>
#include <unordered_map>

#include <drogon/drogon.h>

class WebSessionService {
  class TokenInfo {
   public:
    TokenInfo(uint32_t user_id, uint32_t expire_time)
        : user_id_(user_id), expire_time_(expire_time) {
    }
    [[nodiscard]] uint32_t user_id() const {
      return user_id_;
    }
    [[nodiscard]] uint32_t expire_time() const {
      return expire_time_;
    }
   private:
    uint32_t user_id_;
    uint32_t expire_time_;
  };
 public:
  struct SessionToken {
    std::string access_token;
    std::string refresh_token;
    uint32_t expire_time;
  };
  struct AccessToken {
    std::string access_token;
    uint32_t expire_time;
  };
  drogon::Task<SessionToken> CreateSessionToken(uint32_t user_id);
  uint32_t FindUserIdByAccessToken(const std::string &access_token);
  drogon::Task<AccessToken> RefreshAccessToken(const std::string &refresh_token);
  void StartAutoCleanSessionTask(uint32_t interval,uint32_t expired_time);
  void StopAutoCleanSessionTask();
 private:
  void CleanExpiredSessions();
  std::string NewAccessToken();
  std::string NewRefreshToken(uint32_t user_id);
  std::string InsertAccessToken(uint32_t user_id, uint32_t expire_time);
  drogon::Task<std::string> InsertRefreshToken(uint32_t user_id, uint32_t expire_time);

  std::unordered_map<std::string, TokenInfo> access_token_to_user_id_;
  std::shared_mutex access_mutex_;
  std::atomic_uint32_t session_token_id_ = 1;
  uint32_t timer_id_ = 0;
  uint32_t expired_time_ = 0;
};
