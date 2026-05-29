#include "api_Cmd.h"


namespace api
{
void Cmd::ReloadSsl(const drogon::HttpRequestPtr &req,//NOLINT
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
  drogon::app().reloadSSLFiles();
  auto res = drogon::HttpResponse::newHttpResponse();
  res->setStatusCode(drogon::HttpStatusCode::k200OK);
  callback(res);
}
}// namespace api