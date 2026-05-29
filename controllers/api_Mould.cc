#include "api_Mould.h"
#include "error_message.h"
#include "utils.h"
#include <cstdint>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/value.h>
namespace api{

drogon::Task<> Mould::List(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM mould WHERE owner = ?", user_id);
  Json::Value ret(Json::arrayValue);
  for (auto &row : result) {
    Json::Value mould(Json::objectValue);
    mould["id"] = row["id"].as<uint32_t>();
    mould["name"] = row["name"].as<std::string>();
    mould["prefix"] = row["prefix"].as<std::string>();
    mould["type"] = row["type"].as<int>();
    mould["amount"] = row["amount"].as<uint32_t>();
    mould["session_limit"] = row["session_limit"].as<uint16_t>();
    mould["remark"] = row["remark"].as<std::string>();
    ret.append(mould);
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> Mould::NewMould(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto now_mould_count = co_await db->execSqlCoro("SELECT COUNT(*) FROM mould WHERE owner = ? ", user_id);
  if (now_mould_count[0]["COUNT(*)"].as<uint32_t>() >= 50) {
    HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, MOULD_SUM_LIMIT);
    co_return;
  }
  auto prefix = (*json)["prefix"].asString();
  if (prefix.length() > 5) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest);
    co_return;
  }
  auto r = co_await db->execSqlCoro(
    "INSERT INTO mould(name,prefix,type,amount,session_limit,remark,owner) VALUES(?,?,?,?,?,?,?)",
    (*json)["name"].asString(),
    prefix,
    (*json)["type"].asInt(),
    (*json)["amount"].asUInt(),
    (*json)["session_limit"].asUInt(),
    (*json)["remark"].asString(),
    user_id);
  Json::Value ret;
  if (r.affectedRows() == 1) {
    Json::Value ret(Json::objectValue);
    ret["id"] = static_cast<uint32_t>(r.insertId());
    callback(drogon::HttpResponse::newHttpJsonResponse(ret));
  } else {
    HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError);
  }
  co_return;
}

drogon::Task<> Mould::UpdateMould(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro(
    "UPDATE mould SET name = ?,prefix = ?, type = ?,amount = ?,session_limit = ?, remark = ? WHERE id = ? AND owner = ?",
    (*json)["name"].asString(),
    (*json)["prefix"].asString(),
    (*json)["type"].asInt(),
    (*json)["amount"].asUInt(),
    (*json)["session_limit"].asUInt(),
    (*json)["remark"].asString(),
    (*json)["id"].asUInt(),
    user_id);
  if(r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    callback(drogon::HttpResponse::newHttpResponse());
  }
  co_return;
}

drogon::Task<> Mould::DeleteMould(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro(
    "DELETE FROM mould WHERE id = ? AND owner = ?",
    id,
    user_id);
  Json::Value ret;
  ret["success"] = r.affectedRows() == 1;
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

}//namespace api
