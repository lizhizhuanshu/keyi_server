#pragma once

#include "end_user.h"

#include <drogon/drogon.h>

class EndUserRepository {
 public:
  virtual ~EndUserRepository() = default;
  EndUserRepository() = default;
  EndUserRepository(const EndUserRepository&) = delete;
  EndUserRepository& operator=(const EndUserRepository&) = delete;
  EndUserRepository(EndUserRepository&&) = delete;
  EndUserRepository& operator=(EndUserRepository&&) = delete;
  virtual drogon::Task<EndUserPtr> FindByUserName(const std::string& username,uint32_t project_id,uint32_t user_id) = 0;
  virtual drogon::Task<EndUserPtr> CreateFromKeyCard(const std::string& key_code,uint32_t project_id,
    uint32_t user_id,uint32_t &key_card_id) = 0;
  virtual drogon::Task<uint32_t> Create(std::string user_name,std::string password,
    std::string nickname,
    uint32_t project_id,
    uint32_t user_id,
    uint32_t account_init_mould_id
  ) = 0;
  enum class RechargeCode :uint8_t {
    kRecharge = 0,
    kReplace = 1,
    kUnknownError = 2,
    kChargeTypeOrSessionLimitNotMatch = 3,
    kKeyCardNotExistOrUsed = 4,
    kAccountNotExist = 5
  };

  struct RechargeResult {
    RechargeCode code = RechargeCode::kUnknownError;
    uint32_t amount = 0;
  };

  virtual drogon::Task<RechargeResult> Recharge(uint32_t user_id,uint32_t project_id,const std::string& account_name,
    const std::string& key_card_code,bool force_replace) = 0;
  virtual drogon::Task<bool> IgnoreKeyCard2EndUser(uint32_t account_id,uint32_t key_card_id) = 0;
  virtual drogon::Task<bool> UpdateActive(uint32_t id,bool active) = 0;
  virtual drogon::Task<bool> SubCount(uint32_t id) = 0;
  virtual drogon::Task<bool> UpdatePassword(const std::string &user_name,uint32_t project_id,uint32_t user_id,const std::string& password) = 0;
};
