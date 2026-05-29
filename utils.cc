
#include "utils.h"

#include <atomic>
#include<chrono>
#include <cstdint>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/value.h>
#include <random>

#include "keyi_config.h" 

std::atomic_uint32_t g_now_time = 0;//NOLINT

uint32_t GetNowTime()
{
  return g_now_time.load(std::memory_order_relaxed);
}

void SyncTime(){
  g_now_time.store(
    std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(),
    std::memory_order_relaxed);
}


std::string GenerateToken(size_t length,int type)
{
  static const char alphanum[] =
      "0123456789"
      "abcdefghijklmnopqrstuvwxyz"
      "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  int size = sizeof(alphanum) - 1;
  if(type == 0){
    size = 10;
  }else if(type == 1){
    size = 36;
  }else if(type == 2){
    size = 62;
  }else{
    throw std::invalid_argument("type");
  }
  
  std::string token;
  token.reserve(length);
  static thread_local std::mt19937 generator(std::random_device{}());
  std::uniform_int_distribution<> distribution(0, size-1);
  for (size_t i = 0; i < length; ++i)
  {
    token.push_back(alphanum[distribution(generator)]);
  }
  return token;
}

uint64_t ToExpires(uint32_t seconds)
{
  uint64_t r = seconds;
  return r * 1000;
}

inline static bool isInvalidTokenChar(char c)
{
  return c < '0'|| c > 'z' || (c > '9' && c < 'A') || (c > 'Z' && c < 'a') ;
}

inline static bool isInvalidToken(const std::string &token)
{
  return std::any_of(token.begin(), token.end(), isInvalidTokenChar);
}

bool EarseBearer(std::string &token)
{
  if (token.size() < 7)
  {
    return false;
  }
  if (token.starts_with("Bearer "))
  {
    token.erase(0, 7);
    return true;
  }
  return false;
}

bool IsInvalidAccessToken(const std::string &token)
{
  return token.size() != kAccessTokenLength || isInvalidToken(token);
}

bool IsInvalidRefreshToken(const std::string &token)
{
  return token.size() != kRefreshTokenLength || isInvalidToken(token);
}

void HttpResponseError(std::function<void(const drogon::HttpResponsePtr &)> &callback,
  drogon::HttpStatusCode code,
  const char* error_message)
{
  if (error_message)
  {
    Json::Value ret;
    ret["message"] = error_message;
    auto resp = drogon::HttpResponse::newHttpJsonResponse(ret);
    resp->setStatusCode(code);
    callback(resp);
    return;
  }
  auto resp = drogon::HttpResponse::newHttpResponse();
  resp->setStatusCode(code);
  callback(resp);
}

std::time_t MysqlDatetimeToTimestamp(const std::string& datetime) {
  if (datetime.empty()) return 0;
  std::tm tm = {};
  std::istringstream ss(datetime);
  ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
  if (ss.fail()) {
      throw std::runtime_error("Failed to parse datetime string");
  }
  // 将本地时间转换为 UTC
  #ifdef _WIN32
      std::time_t time = _mkgmtime(&tm);
  #else
      std::time_t time = timegm(&tm);
  #endif
  return time;
}