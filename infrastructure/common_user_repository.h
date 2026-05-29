#pragma once

#include "user.h"
#include "user_repository.h"
#include <drogon/utils/coroutine.h>

class CommonUserRepository:public UserRepository {
public:
  drogon::Task<UserPtr> FindBySecretId(const std::string &secret_id,const std::string &secret_key) override;
  drogon::Task<UserPtr> FindById(uint32_t id) override;
  void AsyncFindById(uint32_t id,std::function<void(UserPtr)> callback) override;
  UserPtr FindByIdOnCache(uint32_t  /*id*/) override {return nullptr;}
  drogon::Task<UserPtr> FindByEmail(const std::string &email) override;
  drogon::Task<int> InsertUser(std::string email,std::string password,
                                std::string nickname,
                                std::string secret_id,
                                std::string secret_key,
                                User::Role role) override;
  drogon::Task<bool> HasUser(const std::string &email) override;
  drogon::Task<bool> UpdatePassword(const std::string &email,const std::string &password) override;
  drogon::Task<bool> Save(UserPtr user) override;
  drogon::Task<bool> Remove(uint32_t id) override;
};
