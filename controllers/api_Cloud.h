#pragma once

#include <drogon/HttpController.h>


namespace api
{
class Cloud : public drogon::HttpController<Cloud>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(Cloud::NewCloudComputing,"",drogon::Post,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::GetCloudComputings,"",drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::DeleteCloudComputing,"/{id}",drogon::Delete,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::UpdateCloudComputing,"/{id}",drogon::Patch,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::UpdateCloudComputingCode,"/{id}/code",drogon::Patch,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::UpdateCloudComputingEnv,"/{id}/env",drogon::Patch,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::GetCloudComputingEnv,"/{id}/env",drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(Cloud::GetCloudComputingCode,"/{id}/code",drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_LIST_END
  drogon::Task<> NewCloudComputing(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> GetCloudComputings(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);


  drogon::Task<> DeleteCloudComputing(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);

  drogon::Task<> UpdateCloudComputing(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);

  drogon::Task<> UpdateCloudComputingCode(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
  drogon::Task<> UpdateCloudComputingEnv(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
  drogon::Task<> GetCloudComputingEnv(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
  drogon::Task<> GetCloudComputingCode(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
};
} // namespace api
