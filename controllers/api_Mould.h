#pragma once

#include <drogon/HttpController.h>


namespace api
{
class Mould : public drogon::HttpController<Mould>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(Mould::List , "/list", drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(Mould::NewMould,"",drogon::Post,"WafMiddleware","LoginFilter");
  METHOD_ADD(Mould::UpdateMould,"",drogon::Put,"WafMiddleware","LoginFilter");
  METHOD_ADD(Mould::DeleteMould,"/{id}",drogon::Delete,"WafMiddleware","LoginFilter");
  METHOD_LIST_END

  drogon::Task<> List(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> NewMould(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> UpdateMould(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> DeleteMould(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
};
}// namespace api
