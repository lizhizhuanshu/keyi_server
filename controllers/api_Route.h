#pragma once

#include <drogon/HttpController.h>


namespace api
{
class Route : public drogon::HttpController<Route>
{
  public:
    METHOD_LIST_BEGIN
    METHOD_ADD(Route::routes,"/list",drogon::Get,"WafMiddleware");
    METHOD_LIST_END
    void routes(const drogon::HttpRequestPtr &req,
      std::function<void(const drogon::HttpResponsePtr &)> &&callback);
};
} //namespace api
