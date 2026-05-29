#include "api_Route.h"

namespace api {
void Route::routes(const drogon::HttpRequestPtr &req,//NOLINT
  std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
  Json::Value ret;
  ret["success"] = true;
  ret["data"] = Json::Value(Json::arrayValue);
  auto resp = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(resp);
}
}// namespace api

