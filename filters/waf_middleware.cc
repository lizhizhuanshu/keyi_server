#include "waf_middleware.h"

#include "application_firewail.h"
#include "service_manager.h"
#include <drogon/HttpAppFramework.h>
#include <drogon/HttpTypes.h>

WafMiddleware::WafMiddleware() : 
  firewail_(ServiceManager::GetInstance().GetService<ApplicationFirewall>()),
  adaptive_blacklisting_service_(ServiceManager::GetInstance().GetService<AdaptiveBlacklistingService>()), 
  has_forwarded_for_(drogon::app().getCustomConfig().get("has_forwarded_for",false).asBool())
{
}

void WafMiddleware::invoke(const drogon::HttpRequestPtr &req,
  drogon::MiddlewareNextCallback &&nextCb,
  drogon::MiddlewareCallback &&mcb)
{
  const auto& ip = has_forwarded_for_ ? req->getHeader("X-Real-IP") : req->peerAddr().toIp();
  if(!firewail_->IsAllowed(ip)) {
    mcb(drogon::HttpResponse::newHttpResponse(drogon::HttpStatusCode::k403Forbidden,drogon::CT_NONE));
    return;
  }
  nextCb([mcb = std::move(mcb),this,ip=ip](const drogon::HttpResponsePtr& res) {
    UpdateScore(ip, res->getStatusCode());
    mcb(res);
  });
}

static uint32_t GetScore(uint16_t code) {
  if(code <400) {
    return 1;
  }
  if(code >= 500) {
    return 5;
  }
  if(code == 401 || code == 403) {
    return 20;
  }
  return 10;
}

void WafMiddleware::UpdateScore(const std::string &ip,drogon::HttpStatusCode code) {
  adaptive_blacklisting_service_->AddScore(ip,GetScore(code));
}


