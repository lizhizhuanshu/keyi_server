#pragma once

#include "charge_type.h"
#include "end_user_repository.h"

class EndUserRepositoryImp:public EndUserRepository {
 public:
  EndUserRepositoryImp() = default;
  ~EndUserRepositoryImp() override = default;
  EndUserRepositoryImp(const EndUserRepositoryImp&) = delete;
  EndUserRepositoryImp& operator=(const EndUserRepositoryImp&) = delete;
  EndUserRepositoryImp(EndUserRepositoryImp&&) = delete;
  EndUserRepositoryImp& operator=(EndUserRepositoryImp&&) = delete;
  drogon::Task<EndUserPtr> FindByUserName(const std::string& username,uint32_t project_id,uint32_t user_id) override;
  drogon::Task<bool> UpdateActive(uint32_t id,bool active) override;
  drogon::Task<EndUserPtr> CreateFromKeyCard(const std::string& key_code,uint32_t project_id,uint32_t user_id,uint32_t &key_card_id) override;
  drogon::Task<bool> SubCount(uint32_t id) override;
  drogon::Task<bool> IgnoreKeyCard2EndUser(uint32_t end_user_id,uint32_t key_card_id) override;
  drogon::Task<uint32_t> Create(std::string username,std::string password,
    std::string nickname,
    uint32_t project_id,
    uint32_t user_id,
    uint32_t end_user_init_mould_id
  ) override;
  drogon::Task<RechargeResult> Recharge(uint32_t user_id,uint32_t project_id,const std::string& account_name,
    const std::string& key_card_code,bool force_replace) override;
  drogon::Task<bool> UpdatePassword(const std::string &user_name,uint32_t project_id,uint32_t user_id,const std::string& password) override;
 private:
  static EndUserPtr CreateEndUser(uint32_t id,uint32_t owner,uint32_t project_id,
    const std::string& username,ChargeType charge_type,
    uint32_t amount_or_time,uint16_t session_limit,bool active,const std::string& password);
};