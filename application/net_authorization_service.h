#pragma once

#include "end_user_repository.h"
#include "cloud_computing_repository.h"
#include "project_repository.h"
#include "result_code.h"
#include "user_repository.h"
#include "value_table.h"

#include <drogon/plugins/Plugin.h>
#include <drogon/utils/coroutine.h>
#include <json/json.h>
#include <shared_mutex>
#include <trantor/net/EventLoop.h>


class NetAuthorizationService{
  class Session {
   public:
    void InitToken(std::string token) {
      token_ = std::move(token);
    }
    void Init(uint32_t user_id,uint32_t account_id,std::string machine_id);
    drogon::Task<> InitCloudComputingId(CloudComputingRepository * cloud_computing_repository,uint32_t cloud_computing_id);
    void CleanLastActionTime() {
      last_action_time_.store(0,std::memory_order_relaxed);
    }

    bool ResetKey();
    bool VerifyKey(const std::string& key);
    bool TryAddCount();

    const std::string& get_token() const {
      return token_;
    }
    const std::string& get_key() const {
      return key_;
    }
    const std::string& get_machine_id() const {
      return machine_id_;
    }
    uint32_t get_user_id() const {
      return user_id_;
    }
    uint32_t get_account_id() const {
      return account_id_;
    }

    uint8_t get_count() const {
      return count_.load(std::memory_order_relaxed);
    }
    uint32_t get_last_action_time() const {
      return last_action_time_.load(std::memory_order_relaxed);
    }

    uint32_t get_cloud_computing_id() const {
      return cloud_computing_id_;
    }

    ValueTable& get_value_table() {
      return value_table;
    }
    uint32_t reset_start_time(uint32_t now_time) {
      return start_time_.exchange(now_time,std::memory_order_relaxed);
    }

    uint32_t get_start_time() const {
      return start_time_.load(std::memory_order_relaxed);
    }
   private:
    std::string token_;
    std::string key_;
    std::string machine_id_;
    uint32_t user_id_ = 0;
    uint32_t account_id_ = 0;
    std::atomic_uint32_t start_time_ = 0;
    std::atomic_uint8_t count_ = 0;
    std::atomic_uint32_t last_action_time_ = 0;
    uint32_t cloud_computing_id_ = 0;
    std::atomic_bool changing_key_ = false;
    ValueTable value_table;
  };
 public:
  NetAuthorizationService(UserRepository *user_repository,
    EndUserRepository *account_repository,
    ProjectRepository *project_repository,
    CloudComputingRepository *cloud_computing_repository,
    CloudFunctionFactory *cloud_function_factory):
  user_repository_(user_repository),
  end_user_repository_(account_repository),
  project_repository_(project_repository),
  cloud_computing_repository_(cloud_computing_repository),
  cloud_function_factory_(cloud_function_factory)
  {
  }

  struct LoginResult {
    ResultCode result;
    std::string session_token;
    std::string session_key;
    std::string notice;
    std::string data;
    uint32_t balance;
    ChargeType charge_type;
  };


  drogon::Task<LoginResult> Login(std::string secret_id,std::string secret_key,
    uint32_t project_id,
    std::string username,std::string password,std::string machine_id);
  ResultCode Tick(const std::string &secret_id,std::string &secret_key,
    const std::string &token,std::string &session_key);
  ResultCode Logout(const std::string &secret_id,std::string &secret_key,
    const std::string &token,const std::string &session_key);
  ResultCode GetValue(const std::string &secret_id,std::string &secret_key,
    const std::string &session_token,const Json::Value &keys,Json::Value &out);
  ResultCode SetValue(const std::string &secret_id,std::string &secret_key,
    const std::string &session_token,const Json::Value &values);
  drogon::Task<ResultCode> CallFunction(const std::string &secret_id,std::string &secret_key,
    const std::string &session_token,const std::string &method_name,const Json::Value &args,Json::Value &ret);

  drogon::Task<ResultCode> GetExtraData(const std::string &secret_id,const std::string &secret_key,
    const std::string &session_token,std::string &extra_data);
  drogon::Task<ResultCode> SetExtraData(const std::string &secret_id,const std::string &secret_key,
    const std::string &session_token,const std::string &extra_data);

  void StartAutoCleanSessionTask(uint32_t interval,uint32_t expired_time);
  void StopAutoCleanSessionTask();

  void StartAutoUpdateOnlineTimeTask();
  void StopAutoUpdateOnlineTimeTask();
 private:
  Session& NewSession();
  void CleanExpiredSession();
  void RecordAndResetAllOnlineTime(const std::string& date);
  void RecordAndResetAllOnlineTimeLoop();
  UserRepository *user_repository_;
  EndUserRepository *end_user_repository_;
  ProjectRepository *project_repository_;
  CloudComputingRepository *cloud_computing_repository_;
  CloudFunctionFactory *cloud_function_factory_;
  std::unordered_map<std::string, Session> sessions_;
  std::shared_mutex session_mutex_;
  std::atomic_uint32_t session_id_count_ = 0;
  uint32_t expired_time_ = 0;
  trantor::TimerId clean_session_timer_id_ = 0;
  trantor::TimerId update_online_time_timer_id_ = 0;
};
