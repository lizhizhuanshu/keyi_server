#pragma once

#include <drogon/HttpController.h>


namespace api
{
class Account : public drogon::HttpController<Account>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(Account::List, "/list", drogon::Get, "WafMiddleware", "LoginFilter");
  METHOD_ADD(Account::Get, "/{id}", drogon::Get, "WafMiddleware", "LoginFilter");
  METHOD_ADD(Account::UpdateActivate, "/{id}/activate/{active}", drogon::Patch, "WafMiddleware", "LoginFilter");
  METHOD_ADD(Account::Delete, "/{id}", drogon::Delete, "WafMiddleware", "LoginFilter");
  METHOD_LIST_END
  drogon::Task<> List(drogon::HttpRequestPtr req, 
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> Get(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t account_id);
  drogon::Task<> UpdateActivate(drogon::HttpRequestPtr req, 
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t account_id,
    int active);
  drogon::Task<> Delete(drogon::HttpRequestPtr req, 
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t account_id);
  
};
} // namespace api
