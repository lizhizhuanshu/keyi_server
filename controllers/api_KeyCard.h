#pragma once
#include <drogon/HttpController.h>


namespace api
{
class KeyCard : public drogon::HttpController<KeyCard>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(KeyCard::List , "/list", drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(KeyCard::NewKeyCard,"",drogon::Post,"WafMiddleware","LoginFilter");
  METHOD_ADD(KeyCard::DeleteKeyCard,"/{id}",drogon::Delete,"WafMiddleware","LoginFilter");
  METHOD_ADD(KeyCard::DeleteKeyCards,"/list",drogon::Delete,"WafMiddleware","LoginFilter");
  METHOD_LIST_END
  drogon::Task<> List(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> NewKeyCard(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> DeleteKeyCard(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
  drogon::Task<> DeleteKeyCards(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

};
}//namespace api
