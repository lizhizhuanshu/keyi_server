#include "api_Cloud.h"
#include "error_message.h"

#include "service/cloud_computing_check.h"
#include "service_manager.h"
#include "user_repository.h"
#include "utils.h"

namespace api {

drogon::Task<> Cloud::NewCloudComputing(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto now_project_count = co_await db->execSqlCoro("SELECT COUNT(*) FROM cloud_computing WHERE owner = ? ", user_id);
  if (now_project_count[0]["COUNT(*)"].as<uint32_t>() >= 50) {
    HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, CLOUD_COMPUTING_SUM_LIMIT);
    co_return;
  }
  std::optional<std::string> code = std::nullopt;
  std::optional<std::string> env = std::nullopt;
  auto cloud_computing_check = ServiceManager::GetInstance().GetService<CloudComputingCheck>();
  if ((*json)["code"].isString()) {
    auto code_str = (*json)["code"].asString();
    std::string error;
    auto result = cloud_computing_check->CheckCode(code_str,error);
    if(result == CloudComputingCheck::CheckCodeResult::kCommonError) {
      HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, error.c_str());
      co_return;
    } else if(result == CloudComputingCheck::CheckCodeResult::kFatalError) {
      HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, error.c_str());
      co_return;
    }
    code = std::move(code_str);
  }
  if ((*json)["env"].isString()) {
    auto env_str = (*json)["env"].asString();
    std::string error;
    if(!cloud_computing_check->CheckEnv(env_str,error)) {
      HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, error.c_str());
      co_return;
    }
    env = std::move(env_str);
  }
  auto r = co_await db->execSqlCoro(
    "INSERT INTO cloud_computing(name,remark,code,env,owner) VALUES(?,?,?,?,?)",
    (*json)["name"].asString(),
    (*json)["remark"].asString(),
    code,
    env,
    user_id
  );
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError);
    co_return;
  }
  Json::Value ret;
  ret["id"] = static_cast<uint32_t>(r.insertId());
  callback(drogon::HttpResponse::newHttpJsonResponse(ret));
  co_return;
}

drogon::Task<> Cloud::GetCloudComputings(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto db = drogon::app().getFastDbClient();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto r = co_await db->execSqlCoro("SELECT * FROM cloud_computing WHERE owner = ? ", user_id);
  Json::Value ret;
  for (auto &row : r) {
    Json::Value cloud_computing(Json::objectValue);
    cloud_computing["id"] = row["id"].as<uint32_t>();
    cloud_computing["name"] = row["name"].as<std::string>();
    cloud_computing["remark"] = row["remark"].as<std::string>();
    ret.append(cloud_computing);
  }
  callback(drogon::HttpResponse::newHttpJsonResponse(ret));
  co_return;
}

static void ResetCloudFunctionOnCache(uint32_t user_id,uint32_t cloud_computing_id) {
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = user_repository->FindByIdOnCache(user_id);
  if(user) {
    user->CloudFunctionChanged(cloud_computing_id);
  }
}

drogon::Task<> Cloud::DeleteCloudComputing(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  auto db = drogon::app().getFastDbClient();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto r = co_await db->execSqlCoro("DELETE FROM cloud_computing WHERE id = ? AND owner = ? ", id, user_id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    ResetCloudFunctionOnCache(user_id,id);
    callback(drogon::HttpResponse::newHttpResponse());
  }
  co_return;
}

drogon::Task<> Cloud::UpdateCloudComputing(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  auto json = req->getJsonObject();
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro("UPDATE cloud_computing SET name = ?, remark = ? WHERE id = ? AND owner = ? ",
    (*json)["name"].asString(), (*json)["remark"].asString(), id, user_id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    callback(drogon::HttpResponse::newHttpJsonResponse(Json::Value()));
  }
  co_return;
}

drogon::Task<> Cloud::UpdateCloudComputingCode(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  auto code = req->getBody();
  auto cloud_computing_check = ServiceManager::GetInstance().GetService<CloudComputingCheck>();
  std::string error;
  auto result = cloud_computing_check->CheckCode(code,error);
  if(result == CloudComputingCheck::CheckCodeResult::kCommonError) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, error.c_str());
    co_return;
  } else if(result == CloudComputingCheck::CheckCodeResult::kFatalError) {
    HttpResponseError(callback, drogon::HttpStatusCode::k403Forbidden, error.c_str());
    co_return;
  }
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro("UPDATE cloud_computing SET code = ? WHERE id = ? AND owner = ? ",
    code, id, user_id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    ResetCloudFunctionOnCache(user_id,id);
    callback(drogon::HttpResponse::newHttpResponse());
  }
  co_return;
}

drogon::Task<> Cloud::UpdateCloudComputingEnv(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  auto env = req->getBody();
  auto cloud_computing_check = ServiceManager::GetInstance().GetService<CloudComputingCheck>();
  std::string error;
  if(!cloud_computing_check->CheckEnv(env,error)) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, error.c_str());
    co_return;
  }
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro("UPDATE cloud_computing SET env = ? WHERE id = ? AND owner = ? ",
    env, id, user_id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    callback(drogon::HttpResponse::newHttpResponse());
  }
  co_return;
}

drogon::Task<> Cloud::GetCloudComputingEnv(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) 
{
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro("SELECT env FROM cloud_computing WHERE id = ?",id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setBody(r[0]["env"].as<std::string>());
    response->setContentTypeCode(drogon::ContentType::CT_APPLICATION_JSON);
    callback(response);
  }
  co_return;
}

drogon::Task<> Cloud::GetCloudComputingCode(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback,
  uint32_t id) {
  uint32_t user_id = req->attributes()->get<uint32_t>("userId");
  auto db = drogon::app().getFastDbClient();
  auto r = co_await db->execSqlCoro("SELECT code FROM cloud_computing WHERE id = ?",id);
  if (r.affectedRows() == 0) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound);
  } else {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setBody(r[0]["code"].as<std::string>());
    response->setContentTypeCode(drogon::ContentType::CT_TEXT_PLAIN);
    callback(response);
  }
  co_return;
}

} // namespace api

