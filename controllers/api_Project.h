#pragma once

#include <drogon/HttpController.h>

namespace api
{
class Project : public drogon::HttpController<Project>
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(Project::List , "/list", drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(Project::NewProject,"",drogon::Post,"WafMiddleware","LoginFilter");
  METHOD_ADD(Project::UpdateProject,"/{id}",drogon::Put,"WafMiddleware","LoginFilter");
  METHOD_ADD(Project::DeleteProject,"/{id}",drogon::Delete,"WafMiddleware","LoginFilter");
  
  METHOD_LIST_END

  drogon::Task<> List(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> NewProject(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> UpdateProject(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
  
  drogon::Task<> DeleteProject(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback,
    uint32_t id);
};
} // namespace api
