#pragma once

#include "adaptive_blacklisting_service.h"
#include "application_firewail.h"
#include <drogon/HttpMiddleware.h>
#include <drogon/HttpTypes.h>

class ApiWafMiddleware : public drogon::HttpMiddleware<ApiWafMiddleware>
{
 public:
  ApiWafMiddleware();
  void invoke(const drogon::HttpRequestPtr &req,
                drogon::MiddlewareNextCallback &&nextCb,
                drogon::MiddlewareCallback &&mcb) override;
 private:
  void UpdateScore(const std::string &ip,const drogon::HttpResponsePtr& res);
  ApplicationFirewall *firewail_;
  AdaptiveBlacklistingService *adaptive_blacklisting_service_;
};