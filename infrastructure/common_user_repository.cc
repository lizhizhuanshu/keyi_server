
#include "common_user_repository.h"
#include "utils.h"
#include <cstdint>
#include <drogon/HttpAppFramework.h>
#include <sys/types.h>
#include <trantor/utils/Logger.h>

static UserPtr makeUserFromRow(const drogon::orm::Row &row){
  return std::make_shared<User>(
    row["id"].as<uint32_t>(),
    static_cast<User::Role>(row["role"].as<uint16_t>()),
    row["email"].as<std::string>(),
    row["password"].as<std::string>(),
    row["nickname"].as<std::string>(),
    row["secret_id"].as<std::string>(),
    row["secret_key"].as<std::string>(),
    row["coin"].as<uint32_t>(),
    row["session_limit"].as<uint16_t>(),
    static_cast<uint32_t>(MysqlDatetimeToTimestamp(row["vip_expired_at"].as<std::string>()))
  );
}

drogon::Task<UserPtr> CommonUserRepository::FindBySecretId(const std::string &secret_id,const std::string &secret_key) {
  auto db = drogon::app().getFastDbClient();
  auto sql = "SELECT * FROM users WHERE secret_id = ? AND secret_key = ?";
  auto r = co_await db->execSqlCoro(sql, secret_id, secret_key);
  if (r.empty()) {
    co_return nullptr;
  }
  co_return makeUserFromRow(r.front());
}

drogon::Task<UserPtr> CommonUserRepository::FindById(uint32_t id){
  auto db = drogon::app().getFastDbClient();
  auto sql = "SELECT * FROM users WHERE id = ?";
  auto r = co_await db->execSqlCoro(sql, id);
  if (r.empty()) {
    co_return nullptr;
  }
  co_return makeUserFromRow(r.front());
}

void CommonUserRepository::AsyncFindById(uint32_t id,std::function<void(UserPtr)> callback){
  auto db = drogon::app().getFastDbClient();
  auto sql = "SELECT * FROM users WHERE id = ?";
  db->execSqlAsync(sql,
    [callback](const drogon::orm::Result &r){
      if (r.empty()) {
        callback(nullptr);
      }else{
        callback(makeUserFromRow(r.front()));
      }
    },
    [callback](const drogon::orm::DrogonDbException &){
      callback(nullptr);
    },id);
}

drogon::Task<UserPtr> CommonUserRepository::FindByEmail(const std::string &email){
  auto db = drogon::app().getFastDbClient();
  auto sql = "SELECT * FROM users WHERE email = ?";
  auto r = co_await db->execSqlCoro(sql, email);
  if (r.empty()) {
    co_return nullptr;
  }
  co_return makeUserFromRow(r.front());
}

drogon::Task<int> CommonUserRepository::InsertUser(std::string email,std::string password,
                                std::string nickname,
                                std::string secret_id,
                                std::string secret_key,
                                User::Role role){
  auto db = drogon::app().getFastDbClient();
  auto sql = "INSERT INTO users(email,password,nickname,secret_id,secret_key,role) VALUES(?,?,?,?,?,?)";
  try {
    auto r = co_await db->execSqlCoro(sql, 
      email, password, nickname, 
      secret_id, secret_key,
      static_cast<u_int16_t>(role));
    co_return 0;
  }catch (const drogon::orm::DrogonDbException &e) {
    std::string error_msg = e.base().what();
    LOG_TRACE<<error_msg;
    co_return error_msg.find("key 'secret_id'") != std::string::npos ? -1 : 1;
  }
}

drogon::Task<bool> CommonUserRepository::HasUser(const std::string &email){
  auto db = drogon::app().getFastDbClient();
  auto sql = "SELECT id FROM users WHERE email = ?";
  auto r = co_await db->execSqlCoro(sql, email);
  co_return !r.empty();
}

drogon::Task<bool> CommonUserRepository::UpdatePassword(const std::string &email,const std::string &password){
  auto db = drogon::app().getFastDbClient();
  auto sql = "UPDATE users SET password = ? WHERE email = ?";
  auto r = co_await db->execSqlCoro(sql, password, email);
  co_return r.affectedRows() == 1;
}

drogon::Task<bool> CommonUserRepository::Save(UserPtr user){
  auto db = drogon::app().getFastDbClient();
  auto sql = "UPDATE users SET role = ?,coin = ?,session_limit = ?,vip_expired_at = ? WHERE id = ?";
  auto r = co_await db->execSqlCoro(sql, 
    static_cast<u_int16_t>(user->get_role()), user->get_coin(),
    user->get_session_limit(), user->get_vip_expired_at(),
    user->get_id());
  co_return r.affectedRows() == 1;
}

drogon::Task<bool> CommonUserRepository::Remove(uint32_t id){
  auto db = drogon::app().getFastDbClient();
  auto sql = "DELETE FROM users WHERE id = ?";
  auto r = co_await db->execSqlCoro(sql, id);
  co_return r.affectedRows() == 1;
}