#include "api_Project.h"
#include "error_message.h"
#include "utils.h"
#include <json/forwards.h>
#include <json/value.h>

namespace api {

drogon::Task<> Project::List(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM project WHERE owner = ?", user_id);
  Json::Value ret(Json::arrayValue);
  for (auto &row : result) {
    Json::Value project(Json::objectValue);
    project["id"] = row["id"].as<uint32_t>();
    project["name"] = row["name"].as<std::string>();
    project["notice"] = row["notice"].as<std::string>();
    project["data"] = row["data"].as<std::string>();
    auto cloud_computing_id_ref = row["cloud_computing_id"];
    if (!cloud_computing_id_ref.isNull()) {
      project["cloud_computing_id"] = cloud_computing_id_ref.as<uint32_t>();
    } else {
      project["cloud_computing_id"] = 0;
    }
    auto account_init_mould_id_ref = row["account_init_mould_id"];
    if (!account_init_mould_id_ref.isNull()) {
      project["account_init_mould_id"] = account_init_mould_id_ref.as<uint32_t>();
    } else {
      project["account_init_mould_id"] = 0;
    }
    ret.append(project);
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> Project::NewProject(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto now_project_count = co_await db->execSqlCoro("SELECT COUNT(*) FROM project WHERE owner = ? ", user_id);
  if (now_project_count[0]["COUNT(*)"].as<uint32_t>() >= 50) {
    HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, PROJECT_SUM_LIMIT);
    co_return;
  }
  std::optional<uint32_t> cloud_computing_id = std::nullopt;
  auto cloud_computing_id_ref = (*json)["cloud_computing_id"];
  if (cloud_computing_id_ref.isUInt()) {
    auto v = cloud_computing_id_ref.asUInt();
    if (v > 0) {
      cloud_computing_id = v;
    }
  }
  std::optional<uint32_t> account_init_mould_id = std::nullopt;
  auto account_init_mould_id_ref = (*json)["account_init_mould_id"];
  if (account_init_mould_id_ref.isUInt()) {
    auto v = account_init_mould_id_ref.asUInt();
    if (v > 0) {
      account_init_mould_id = v;
    }
  }
  auto r = co_await db->execSqlCoro(
    "INSERT INTO project (name,notice,data,owner,cloud_computing_id,account_init_mould_id) VALUES(?,?,?,?,?,?)",
    (*json)["name"].asString(),
    (*json)["notice"].asString(),
    (*json)["data"].asString(),
    user_id,
    cloud_computing_id,
    account_init_mould_id);
  Json::Value ret;
  ret["id"] = static_cast<uint32_t>(r.insertId());
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> Project::UpdateProject(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  std::optional<uint32_t> cloud_computing_id = std::nullopt;
  auto cloud_computing_id_ref = (*json)["cloud_computing_id"];
  if (cloud_computing_id_ref.isUInt()) {
    auto v = cloud_computing_id_ref.asUInt();
    if (v>0) cloud_computing_id = v;
  }
  std::optional<uint32_t> account_init_mould_id = std::nullopt;
  auto account_init_mould_id_ref = (*json)["account_init_mould_id"];
  if (account_init_mould_id_ref.isUInt()) {
    auto v = account_init_mould_id_ref.asUInt();
    if (v>0) account_init_mould_id = v;
  }
  auto r = co_await db->execSqlCoro(
    "UPDATE project SET name = ?,notice = ?,data = ?,cloud_computing_id = ?,account_init_mould_id = ? WHERE id = ? AND owner = ?",
    (*json)["name"].asString(),
    (*json)["notice"].asString(),
    (*json)["data"].asString(),
    cloud_computing_id,
    account_init_mould_id,
    id,
    user_id);
  if (r.affectedRows() == 1) {
    callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::CT_NONE));
  } else {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, PROJECT_NOT_EXISTS);
  }
  co_return;
}

drogon::Task<> Project::DeleteProject(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro(
    "DELETE FROM project WHERE id = ? AND owner = ?",
    id,
    user_id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, PROJECT_NOT_EXISTS);
  } else {
    callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::CT_NONE));
  }
  co_return;
}

}//namespace api
