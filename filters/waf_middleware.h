#pragma once

#include "adaptive_blacklisting_service.h"
#include "application_firewail.h"
#include <drogon/HttpMiddleware.h>
#include <drogon/HttpTypes.h>
class WafMiddleware : public drogon::HttpMiddleware<WafMiddleware>
{
 public:
  WafMiddleware();
  void invoke(const drogon::HttpRequestPtr &req,
                drogon::MiddlewareNextCallback &&nextCb,
                drogon::MiddlewareCallback &&mcb) override;
 private:
  void UpdateScore(const std::string &ip,drogon::HttpStatusCode code);
  ApplicationFirewall *firewail_;
  AdaptiveBlacklistingService *adaptive_blacklisting_service_;
  bool has_forwarded_for_;
};