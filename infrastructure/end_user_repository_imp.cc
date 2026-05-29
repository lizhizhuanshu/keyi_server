#include "end_user_repository_imp.h"
#include "mould_type.h"
#include "utils.h"
drogon::Task<EndUserPtr> EndUserRepositoryImp::FindByUserName(const std::string& username,uint32_t project_id,uint32_t user_id) {
  auto db = drogon::app().getFastDbClient();
  auto row = co_await db->execSqlCoro(
    "SELECT * FROM account WHERE username = ? AND project_id = ? AND owner = ?",
    username,project_id,user_id
  );
  if (row.size() == 0) {
    co_return nullptr;
  }
  auto account_row = row[0];
  std::string password;
  if (account_row["password"].isNull()) {
    password = "";
  } else {
    password = account_row["password"].as<std::string>();
  }

  co_return CreateEndUser(account_row["id"].as<uint32_t>(),
  user_id,account_row["project_id"].as<uint32_t>(),
    account_row["username"].as<std::string>(),
    static_cast<ChargeType>(account_row["charge_type"].as<int>()),
    account_row["amount_or_expired_time"].as<uint32_t>(),
    account_row["session_limit"].as<uint16_t>(),
    account_row["active"].as<bool>(),password);
}


drogon::Task<bool> EndUserRepositoryImp::UpdateActive(uint32_t id,bool active) {
  auto db = drogon::app().getFastDbClient();
  auto row = co_await db->execSqlCoro("UPDATE account SET active = ? WHERE id = ?",active,id);
  co_return row.affectedRows() > 0;
}

template<typename EndUserType>
EndUserPtr CreatePasswordAccount(uint32_t id,uint32_t owner,uint32_t project_id,
  const std::string& username,uint32_t amount_or_time,
  uint16_t session_limit,bool active,const std::string& password) {
  auto account = std::make_shared<EndUserType>(id,owner,project_id,username,active,session_limit,amount_or_time);
  account->SetPassword(password);
  return account;
}

EndUserPtr EndUserRepositoryImp::CreateEndUser(uint32_t id,uint32_t owner,uint32_t project_id,
  const std::string& username,ChargeType charge_type,uint32_t amount_or_time,uint16_t session_limit,bool active,const std::string& password) {
  if (password.empty()) {
    if(charge_type == ChargeType::kTime) {
      if(session_limit == 1) {
        return std::make_shared<OneSessionTimeEndUser>(id,owner,project_id,
          username,active,session_limit,amount_or_time);
      }
      return std::make_shared<MultiSessionTimeEndUser>(id,owner,project_id,
        username,active,session_limit,amount_or_time);
    }
    if (session_limit == 1) {
      return std::make_shared<OneSessionEndUser>(id,owner,project_id,
        username,active,session_limit,amount_or_time);
    }
    return std::make_shared<MultiSessionEndUser>(id,owner,project_id,
      username,active,session_limit,amount_or_time);
  }
  if(charge_type == ChargeType::kTime) {
    if(session_limit == 1) {
      return CreatePasswordAccount<PasswordOneSessionTimeEndUser>(id,owner,project_id,
        username,amount_or_time,session_limit,active,password);
    }
    return CreatePasswordAccount<PasswordMultiSessionTimeEndUser>(id,owner,project_id,
      username,amount_or_time,session_limit,active,password);
  }
  if (session_limit == 1) {
    return CreatePasswordAccount<PasswordOneSessionEndUser>(id,owner,project_id,
      username,amount_or_time,session_limit,active,password);
  }
  return CreatePasswordAccount<PasswordMultiSessionEndUser>(id,owner,project_id,
    username,amount_or_time,session_limit,active,password);
}

drogon::Task<EndUserPtr> EndUserRepositoryImp::CreateFromKeyCard(const std::string& key_code,uint32_t project_id,uint32_t user_id,uint32_t &key_card_id) {
  auto db = drogon::app().getFastDbClient();

  auto rows = co_await db->execSqlCoro(
    "SELECT * FROM key_card WHERE code = ? AND owner = ? AND project_id = ? AND account_id IS NULL",
    key_code,user_id,project_id
  );
  if (rows.size() == 0) {
    co_return nullptr;
  }
  auto key_card_row = rows[0];
  auto amount = key_card_row["amount"].as<uint32_t>();
  auto charge_type = static_cast<ChargeType>(key_card_row["charge_type"].as<uint8_t>());
  if(charge_type == ChargeType::kTime) {
    amount += GetNowTime();
  }
  auto session_limit = key_card_row["session_limit"].as<uint16_t>();
  auto transaction = co_await db->newTransactionCoro();
  auto r = co_await transaction->execSqlCoro(
    "INSERT INTO account(owner,project_id,username,nickname,charge_type,amount_or_expired_time,session_limit,active) VALUES(?,?,?,?,?,?,?,?)",
    user_id,
    project_id,
    key_code,
    key_card_row["name"].as<std::string>(),
    static_cast<int>(charge_type),
    amount,
    session_limit,
    true
  );
  if (r.affectedRows() == 0) {
    transaction->rollback();
    co_return nullptr;
  }
  auto account_id = r.insertId();
  key_card_id = key_card_row["id"].as<uint32_t>();
  r = co_await transaction->execSqlCoro("UPDATE key_card SET account_id = ? WHERE id = ?",
    account_id,key_card_id
  );
  if (r.affectedRows() == 0) {
    transaction->rollback();
    co_return nullptr;
  }
  co_return CreateEndUser(
    account_id,
    user_id,
    project_id,
    key_code,
    charge_type,
    amount,
    session_limit,
    true,""
  );
}

drogon::Task<bool> EndUserRepositoryImp::SubCount(uint32_t id) {
  auto db = drogon::app().getFastDbClient();
  auto row = co_await db->execSqlCoro(
    "UPDATE account SET amount_or_expired_time = amount_or_expired_time -1 WHERE id = ? AND amount_or_expired_time > 0",
    id
  );
  co_return row.affectedRows() > 0;
}

drogon::Task<bool> EndUserRepositoryImp::IgnoreKeyCard2EndUser(uint32_t end_user_id,uint32_t key_card_id) {
  auto db = drogon::app().getFastDbClient();
  auto transaction = co_await db->newTransactionCoro();
  auto r = co_await transaction->execSqlCoro("UPDATE key_card SET account_id = NULL WHERE id = ? AND account_id = ?",
    key_card_id,end_user_id);
  if(r.affectedRows() == 0) {
    co_return false;
  }
  r = co_await transaction->execSqlCoro("DELETE FROM account WHERE id = ?",end_user_id);
  if(r.affectedRows() == 0) {
    transaction->rollback();
    co_return false;
  }
  co_return true;
}

drogon::Task<uint32_t> EndUserRepositoryImp::Create(std::string username,std::string password,
  std::string nickname,
  uint32_t project_id,
  uint32_t user_id,
  uint32_t end_user_init_mould_id
  ) 
{
  auto db = drogon::app().getFastDbClient();
  auto charge_type = ChargeType::kCount;
  uint32_t amount_or_time = 0;
  uint16_t session_limit = 1;
  
  if (end_user_init_mould_id != 0) { 
    auto row = co_await db->execSqlCoro("SELECT * FROM mould WHERE id = ? AND owner = ?",end_user_init_mould_id,user_id);
    if (row.size() == 0) {
      co_return 0;
    }
    auto mould_row = row[0];
    auto mould_type = static_cast<MouldType>(mould_row["type"].as<int>());
    amount_or_time = MouldTypeToAmount(mould_row["amount"].as<uint32_t>(),mould_type);
    session_limit = mould_row["session_limit"].as<uint16_t>();
    if(mould_type != MouldType::kCount) {
      charge_type = ChargeType::kTime;
      amount_or_time += GetNowTime();
    }
  }
  
  auto r = co_await db->execSqlCoro(
    "INSERT INTO account(owner,project_id,username,password,nickname,charge_type,amount_or_expired_time,session_limit,active) VALUES(?,?,?,?,?,?,?,?,?)",
    user_id,
    project_id,
    username,
    password,
    nickname,
    static_cast<int>(charge_type),
    amount_or_time,
    session_limit,
    true
  );
  if (r.affectedRows() == 0) {
    co_return 0;
  }
  co_return r.insertId();
}

bool EndUserIsExpired(uint32_t amount_or_time,ChargeType charge_type) {
  if(charge_type == ChargeType::kTime) {
    return amount_or_time < GetNowTime();
  }
  return amount_or_time == 0;
}

drogon::Task<bool> RemoveUnusedKeyCard(std::shared_ptr<drogon::orm::Transaction> transaction,uint32_t key_card_id,uint32_t user_id) {
  auto r = co_await transaction->execSqlCoro("DELETE FROM key_card WHERE id = ? AND owner = ? AND account_id IS NULL",
    key_card_id,user_id);
  co_return r.affectedRows() > 0;
}

drogon::Task<EndUserRepository::RechargeResult> EndUserRepositoryImp::Recharge(uint32_t user_id,uint32_t project_id,const std::string& account_name,
  const std::string& key_card_code,bool force_replace) {
  auto db = drogon::app().getFastDbClient();
  auto row = co_await db->execSqlCoro("SELECT * FROM key_card WHERE code = ? AND owner = ? AND project_id = ? AND account_id IS NULL",
    key_card_code,user_id,project_id);
  if (row.size() == 0) {
    co_return {RechargeCode::kKeyCardNotExistOrUsed};
  }
  auto key_card_row = row[0];
  auto key_card_id = key_card_row["id"].as<uint32_t>();
  auto key_card_amount = key_card_row["amount"].as<uint32_t>();
  auto key_card_charge_type = static_cast<ChargeType>(key_card_row["charge_type"].as<int>());
  auto key_card_session_limit = key_card_row["session_limit"].as<uint16_t>();

  row = co_await db->execSqlCoro("SELECT * FROM account WHERE username = ? AND project_id = ? AND owner = ?",
    account_name,project_id,user_id);
  if (row.size() == 0) {
      co_return {RechargeCode::kAccountNotExist};
  }
  auto end_user_row = row[0];
  auto end_user_id = end_user_row["id"].as<uint32_t>();
  auto end_user_amount = end_user_row["amount_or_expired_time"].as<uint32_t>();
  auto end_user_charge_type = static_cast<ChargeType>(end_user_row["charge_type"].as<int>());
  auto end_user_session_limit = end_user_row["session_limit"].as<uint16_t>();
  auto now_time = GetNowTime();
  if(end_user_charge_type == key_card_charge_type && end_user_session_limit == key_card_session_limit) {
    if(end_user_charge_type == ChargeType::kTime) {
      auto base_time = end_user_amount>now_time ? end_user_amount : now_time;
      auto new_amount = base_time + key_card_amount;
      auto transaction = co_await db->newTransactionCoro();
      auto r = co_await transaction->execSqlCoro("UPDATE account SET amount_or_expired_time = ? WHERE id = ? AND amount_or_expired_time = ?",
        new_amount,end_user_id,end_user_amount);
      if(r.affectedRows() == 0) {
        transaction->rollback();
        co_return {RechargeCode::kAccountNotExist};
      }
      if(!co_await RemoveUnusedKeyCard(transaction,key_card_id,user_id)) {
        transaction->rollback();
        co_return {RechargeCode::kKeyCardNotExistOrUsed};
      }
      co_return {end_user_amount>now_time ?RechargeCode::kRecharge:RechargeCode::kReplace,key_card_amount};
    } else {
      auto transaction = co_await db->newTransactionCoro();
      auto r = co_await transaction->execSqlCoro("UPDATE account SET amount_or_expired_time = amount_or_expired_time + ? WHERE id = ? AND owner = ?",
        key_card_amount,end_user_id,user_id);
      if(r.affectedRows() == 0) {
        transaction->rollback();
        co_return {RechargeCode::kAccountNotExist};
      }
      if(!co_await RemoveUnusedKeyCard(transaction,key_card_id,user_id)) {
        transaction->rollback();
        co_return {RechargeCode::kKeyCardNotExistOrUsed};
      }
      co_return {RechargeCode::kRecharge,key_card_amount};
    }
  } 
  else if(EndUserIsExpired(end_user_amount,end_user_charge_type)
    || force_replace) 
  {
    auto new_amount = key_card_amount;
    if(key_card_charge_type == ChargeType::kTime) {
      new_amount += now_time;
    }
    auto transaction = co_await db->newTransactionCoro();
    auto r = co_await transaction->execSqlCoro("UPDATE account SET charge_type = ?,amount_or_expired_time = ?,session_limit = ? WHERE id = ? AND owner = ?",
      static_cast<int>(key_card_charge_type),new_amount,key_card_session_limit,end_user_id,user_id);
    if(r.affectedRows() == 0) {
      transaction->rollback();
      co_return {RechargeCode::kAccountNotExist};
    }
    if(!co_await RemoveUnusedKeyCard(transaction,key_card_id,user_id)) {
      transaction->rollback();
        co_return {RechargeCode::kKeyCardNotExistOrUsed};
    }
    co_return {RechargeCode::kReplace,key_card_amount};
  }
  co_return {RechargeCode::kChargeTypeOrSessionLimitNotMatch};
}

drogon::Task<bool> EndUserRepositoryImp::UpdatePassword(const std::string &user_name,uint32_t project_id,uint32_t user_id,const std::string& password) {
  auto db = drogon::app().getFastDbClient();
  auto row = co_await db->execSqlCoro("UPDATE account SET password = ? WHERE username = ? AND project_id = ? AND owner = ?",
    password,user_name,project_id,user_id);
  co_return row.affectedRows() > 0;
}
