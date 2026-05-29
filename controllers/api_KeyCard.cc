#include "api_KeyCard.h"

#include "error_message.h"
#include "service_manager.h"
#include "utils.h"
#include <cstdint>
#include <drogon/HttpTypes.h>
#include <json/value.h>
#include <trantor/utils/Logger.h>

namespace api {

drogon::Task<> api::KeyCard::List(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM key_card WHERE owner = ? AND account_id IS NULL", user_id);
  Json::Value ret(Json::arrayValue);
  for (auto &row : result) {
    Json::Value keycard(Json::objectValue);
    keycard["id"] = row["id"].as<uint32_t>();
    keycard["name"] = row["name"].as<std::string>();
    keycard["code"] = row["code"].as<std::string>();
    keycard["owner"] = row["owner"].as<uint32_t>();
    keycard["project_id"] = row["project_id"].as<uint32_t>();
    keycard["charge_type"] = row["charge_type"].as<uint8_t>();
    keycard["amount"] = row["amount"].as<uint32_t>();
    keycard["session_limit"] = row["session_limit"].as<uint16_t>();
    ret.append(keycard);
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> KeyCard::NewKeyCard(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto project_id = (*json)["project_id"].asUInt();
  auto count = (*json)["count"].asUInt();
  if (count == 0 || count >100) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, "数量不能为0或大于100");
    co_return;
  }
  auto now_keycard_count = co_await db->execSqlCoro("SELECT COUNT(*) FROM key_card WHERE owner = ? ", user_id);
  if (now_keycard_count[0]["COUNT(*)"].as<uint32_t>() + count > 5000) {
    HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, KEYCARD_SUM_LIMIT);
    co_return;
  }
  auto prefix = (*json)["prefix"].asString();
  if (prefix.length() > 5) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, "前缀长度不能大于5");
    co_return;
  }
  auto name = (*json)["name"].asString();
  auto amount = (*json)["amount"].asUInt();
  auto charge_type = (*json)["charge_type"].asUInt();
  auto session_limit = (*json)["session_limit"].asUInt();
  uint32_t now_count = 0;
  Json::Value data(Json::arrayValue);
  std::string token;
  for(uint32_t i = 0; i < count*5; i++){
    token = prefix + GenerateToken(24-prefix.length());
    auto r = co_await db->execSqlCoro(
      "INSERT INTO key_card(name,code,owner,amount,session_limit,project_id,charge_type) VALUES(?,?,?,?,?,?,?)",
      name,
      token,
      user_id,
      amount,
      session_limit,
      project_id,
      charge_type);
    if(r.affectedRows() == 1){
      Json::Value keycard(Json::objectValue);
      keycard["id"] = static_cast<uint32_t>(r.insertId());
      keycard["name"] = name;
      keycard["code"] = token;
      keycard["amount"] = amount;
      keycard["session_limit"] = session_limit;
      keycard["project_id"] = project_id;
      keycard["charge_type"] = charge_type;
      data.append(keycard);
      if(++now_count >= count){
        break;
      }
    }
  }

  Json::Value ret;
  ret["success"] = now_count>0;
  ret["count"] = now_count;
  ret["data"] = data;
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> KeyCard::DeleteKeyCard(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro(
    "DELETE FROM key_card WHERE owner = ? AND id = ?",
    user_id,
    id);
  if (r.affectedRows() > 0) {
    callback(drogon::HttpResponse::newHttpResponse());
  } else {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, "未找到卡密");
  }
  co_return;
}

drogon::Task<> KeyCard::DeleteKeyCards(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto body = req->jsonObject();
  auto ids = (*body)["ids"];
  if (!ids.isArray()) {
    HttpResponseError(callback, drogon::k400BadRequest);
    co_return;
  }
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro(
    "DELETE FROM key_card WHERE owner = ? AND id IN ("+ JoinNumber<uint32_t>(ids) +")",
    user_id);
  if(r.affectedRows() > 0){
    callback(drogon::HttpResponse::newHttpResponse());
  }else{
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, "未找到卡密");
  }
  co_return;
}


}// namespace api


// Add definition of your processing function here
