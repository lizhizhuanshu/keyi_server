#pragma once

#include <drogon/HttpController.h>


namespace api
{
class Cmd : public drogon::HttpController<Cmd>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(Cmd::ReloadSsl, "/ssl/certificate", drogon::Post,"drogon::LocalHostFilter");
  METHOD_LIST_END
  void ReloadSsl(const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback);
};
}// namespace api
