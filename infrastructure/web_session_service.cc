#include "web_session_service.h"
#include "keyi_config.h"
#include "utils.h"


drogon::Task<WebSessionService::SessionToken> WebSessionService::CreateSessionToken(uint32_t user_id) {
  auto now_time = GetNowTime();
  auto access_token = InsertAccessToken(user_id, now_time+kOneHourSeconds);
  auto refresh_token = co_await InsertRefreshToken(user_id, now_time+kOneWeekSeconds);
  co_return {access_token, refresh_token, now_time+kOneHourSeconds-10};
}

uint32_t WebSessionService::FindUserIdByAccessToken(const std::string &access_token) {
  std::shared_lock lock(access_mutex_);
  auto it = access_token_to_user_id_.find(access_token);
  if (it == access_token_to_user_id_.end()) {
    return 0;
  }
  if( it->second.expire_time() < GetNowTime()) {
    return 0;
  }
  return it->second.user_id();
}

drogon::Task<WebSessionService::AccessToken> WebSessionService::RefreshAccessToken(const std::string &refresh_token) {
  auto db_client = drogon::app().getFastDbClient();
  auto row = co_await db_client->execSqlCoro(
    "SELECT owner FROM session_token WHERE token = ? AND DATEDIFF(CURRENT_TIMESTAMP(), created_at) < 7",
    refresh_token);
  if (row.empty()) {
    co_return {};
  }
  auto user_id = row[0]["owner"].as<uint32_t>();
  auto now_time = GetNowTime();
  auto access_token = InsertAccessToken(user_id, now_time+kOneHourSeconds);
  co_return {access_token, now_time+kOneHourSeconds};
}

void WebSessionService::CleanExpiredSessions() {
  auto now_time = GetNowTime();
  std::unique_lock lock(access_mutex_);
  for (auto it = access_token_to_user_id_.begin(); it != access_token_to_user_id_.end();) {
    if (it->second.expire_time() < now_time) {
      it = access_token_to_user_id_.erase(it);
    } else {
      ++it;
    }
  }
}

std::string WebSessionService::NewAccessToken() {
  auto header = ToHexString<uint32_t>(session_token_id_++);
  return GenerateToken(kAccessTokenLength-header.size(),1) + header;
}

std::string WebSessionService::NewRefreshToken(uint32_t user_id) {
  auto header = ToHexString<uint32_t>(user_id) + ToHexString<uint32_t>(session_token_id_++);
  return GenerateToken(kRefreshTokenLength-header.size(),1) + header;
}

std::string WebSessionService::InsertAccessToken(uint32_t user_id, uint32_t expire_time) {
  TokenInfo token_info(user_id, expire_time);
  std::unique_lock lock(access_mutex_);
  while (true) {
    auto it = access_token_to_user_id_.emplace(NewAccessToken(), token_info);
    if (it.second) {
      return it.first->first;
    }
  }
}

drogon::Task<std::string> WebSessionService::InsertRefreshToken(uint32_t user_id, uint32_t expire_time) {
  auto db_client = drogon::app().getFastDbClient();
  auto refresh_token = NewRefreshToken(user_id);
  while (true) {
    auto row = co_await db_client->execSqlCoro(
      "INSERT INTO session_token (owner, token) VALUES (?, ?)",
      user_id, refresh_token);
    if (row.affectedRows() == 1) {
      co_return refresh_token;
    }
    refresh_token = NewRefreshToken(user_id);
  }
}

void WebSessionService::StartAutoCleanSessionTask(uint32_t interval,uint32_t expired_time) {
  assert(interval > 0 && expired_time > 0);
  assert(timer_id_ == 0);
  expired_time_ = expired_time;
  timer_id_ = drogon::app().getLoop()->runEvery(interval,
    [this]() {
      CleanExpiredSessions();
    });
}

void WebSessionService::StopAutoCleanSessionTask() {
  assert(timer_id_ != 0);
  drogon::app().getLoop()->invalidateTimer(timer_id_);
  timer_id_ = 0;
}
