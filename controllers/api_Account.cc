#include "api_Account.h"
#include "service_manager.h"
#include "user_repository.h"
#include <drogon/HttpResponse.h>
#include <functional>
#include <json/value.h>

namespace api {

static Json::Value GetAccount(const drogon::orm::Row &row){
  Json::Value account(Json::objectValue);
  account["id"] = row["id"].as<uint32_t>();
  account["username"] = row["username"].as<std::string>();
  account["nickname"] = row["nickname"].as<std::string>();
  account["charge_type"] = row["charge_type"].as<uint8_t>();
  account["amount_or_expired_time"] = row["amount_or_expired_time"].as<uint32_t>();
  account["session_limit"] = row["session_limit"].as<uint16_t>();
  account["active"] = row["active"].as<bool>();
  account["last_login_at"] = row["last_login_at"].as<std::string>();
  account["project_id"] = row["project_id"].as<uint32_t>();
  return account;
}

drogon::Task<> Account::List(drogon::HttpRequestPtr req,
 std::function<void(const drogon::HttpResponsePtr &)> callback)
{
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM account WHERE owner = ?", user_id);
  Json::Value ret(Json::arrayValue);
  for (auto &row : result) {
    ret.append(GetAccount(row));
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> Account::Get(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t account_id)
{
  auto db = drogon::app().getFastDbClient();
  auto user_id = req->attributes()->get<uint32_t>("userId");
  auto result = co_await db->execSqlCoro("SELECT * FROM account WHERE id = ? AND owner = ?", account_id, user_id);
  if (result.size() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, "账户不存在");
    co_return;
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(GetAccount(result[0]));
  callback(res);
  co_return;
}

drogon::Task<> Account::UpdateActivate(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t account_id,
  int active)
{
  auto db = drogon::app().getFastDbClient();
  auto user_id = req->attributes()->get<uint32_t>("userId");
  active = active ? 1 : 0;
  auto result = co_await db->execSqlCoro(
    "UPDATE account SET active = ? WHERE id = ? AND owner = ?", active, account_id, user_id);
  if (result.affectedRows() > 0) {
    auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
    auto user = user_repository->FindByIdOnCache(user_id);
    if (user) {
      auto account = user->FindEndUser(account_id);
      if(account) {
        account->set_active(active);
      }
    }
  }
  Json::Value ret(Json::objectValue);
  ret["success"] = result.affectedRows() > 0;
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> Account::Delete(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t account_id)
{
  auto db = drogon::app().getFastDbClient();
  auto user_id = req->attributes()->get<uint32_t>("userId");
  auto result = co_await db->execSqlCoro(
    "DELETE FROM account WHERE id = ? AND owner = ?", account_id, user_id);
  if (result.affectedRows() > 0) {
    auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
    auto user = user_repository->FindByIdOnCache(user_id);
    if (user) {
      user->RemoveEndUser(account_id);
    }
  }
  Json::Value ret(Json::objectValue);
  ret["success"] = result.affectedRows() > 0;
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
}

} //namespace api
