#pragma once

#include "user.h"
#include <drogon/utils/coroutine.h>
class UserRepository {//NOLINT
 public:
  virtual ~UserRepository() = default;
  virtual drogon::Task<UserPtr> FindById(uint32_t id) = 0;
  virtual void AsyncFindById(uint32_t id,std::function<void(UserPtr)> callback) = 0;
  virtual UserPtr FindByIdOnCache(uint32_t id) = 0;
  virtual drogon::Task<UserPtr> FindBySecretId(const std::string &secret_id,const std::string &secret_key) = 0;
  virtual drogon::Task<UserPtr> FindByEmail(const std::string &email) = 0;
  virtual drogon::Task<int> InsertUser(std::string email,std::string password,
                                std::string nickname,
                                std::string secret_id,
                                std::string secret_key,
                                User::Role role) = 0;
  virtual drogon::Task<bool> Remove(uint32_t id) = 0;
  virtual drogon::Task<bool> HasUser(const std::string &email) = 0;
  virtual drogon::Task<bool> UpdatePassword(const std::string &email,const std::string &password) = 0;
  virtual drogon::Task<bool> Save(UserPtr user) = 0;
};