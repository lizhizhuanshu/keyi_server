

#pragma once

#include <cstddef>
#include <cstdint>
#include <drogon/HttpTypes.h>
#include <json/value.h>
#include <string>

#include <drogon/drogon.h>

uint32_t GetNowTime();
void SyncTime();

std::string GenerateToken(size_t length = 16,int type = 2);

uint64_t ToExpires(uint32_t seconds);

bool EarseBearer(std::string &token);
bool IsInvalidAccessToken(const std::string &token);

bool IsInvalidRefreshToken(const std::string &token);

void HttpResponseError(std::function<void(const drogon::HttpResponsePtr &)> &callback,
  drogon::HttpStatusCode code,const char* error_message = nullptr);

std::time_t MysqlDatetimeToTimestamp(const std::string& datetime);

template<typename T>
std::string ToHexString(T value) {
  std::stringstream ss;
  ss<<std::setw(sizeof(T)*2)<<std::setfill('0')<<std::hex<<value;
  return ss.str();
}


template <typename T>
std::string JoinNumber(const Json::Value &array) {
  std::string result;
  for (auto &item : array) {
    result += std::to_string(item.as<T>());
    result += ",";
  }
  if (!result.empty()) {
    result.pop_back();
  }
  return result;
}