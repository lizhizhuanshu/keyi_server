#pragma once

#include "common_user_repository.h"
#include "user_repository.h"
#include <drogon/utils/coroutine.h>

#include <shared_mutex>

class UserCachedRepository: public UserRepository {
  struct Item {
    UserPtr user;
    std::atomic_uint32_t last_active_time;
  };
 public:
  drogon::Task<UserPtr> FindById(uint32_t id) override;
  void AsyncFindById(uint32_t id,std::function<void(UserPtr)> callback) override;
  UserPtr FindByIdOnCache(uint32_t id) override;
  drogon::Task<UserPtr> FindBySecretId(const std::string &secret_id,const std::string &secret_key) override;
  drogon::Task<UserPtr> FindByEmail(const std::string &email) override;
  drogon::Task<int> InsertUser(std::string email,std::string password,
                                std::string nickname,
                                std::string secret_id,
                                std::string secret_key,
                                User::Role role) override;
  drogon::Task<bool> Remove(uint32_t id) override;
  drogon::Task<bool> HasUser(const std::string &email) override;
  drogon::Task<bool> UpdatePassword(const std::string &email,const std::string &password) override;
  drogon::Task<bool> Save(UserPtr user) override;
  void StartAutoCleanCacheTask(uint32_t clean_interval_time,uint32_t expired_time);
  void StopAutoCleanCacheTask();
 private:
  UserPtr RawFindById(uint32_t id);
  UserPtr RawFindBySecretId(const std::string& secret_id,const std::string& secret_key);
  UserPtr RawFindByEmail(const std::string& email);
  void TryInsert(UserPtr& user);
  void CleanExpiredUserCache();
  CommonUserRepository repository_;
  std::unordered_map<uint32_t,Item> user_map_;
  std::unordered_map<std::string,uint32_t> email_map_;
  std::unordered_map<std::string,uint32_t> secret_id_map_;
  std::shared_mutex mutex_;
  uint32_t expired_time_ = 0;
  trantor::TimerId timer_id_ = 0;
};