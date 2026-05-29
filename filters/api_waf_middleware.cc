#include "api_waf_middleware.h"
#include "result_code.h"
#include "service_manager.h"

ApiWafMiddleware::ApiWafMiddleware() : 
  firewail_(ServiceManager::GetInstance().GetService<ApplicationFirewall>()),
  adaptive_blacklisting_service_(ServiceManager::GetInstance().GetService<AdaptiveBlacklistingService>())
{
}

void ApiWafMiddleware::invoke(const drogon::HttpRequestPtr &req,
  drogon::MiddlewareNextCallback &&nextCb,
  drogon::MiddlewareCallback &&mcb)
{
  const auto& ip = req->peerAddr().toIp();
  if(!firewail_->IsAllowed(ip)) {
    mcb(drogon::HttpResponse::newHttpResponse(drogon::HttpStatusCode::k403Forbidden,drogon::CT_NONE));
    return;
  }
  nextCb([mcb = std::move(mcb),this,ip=ip](const drogon::HttpResponsePtr& res) {
    UpdateScore(ip, res);
    mcb(res);
  });
}

static uint32_t GetScore(ResultCode code) {
  switch (code) {
    case ResultCode::kSuccess:
      return 0;
    case ResultCode::kInvalidSecretIdOrKey:
    case ResultCode::kInvalidSessionTokenOrKey:
    case ResultCode::kInvalidAccountOrPassword:
    case ResultCode::kTooManyRequests:
    case ResultCode::kInvalidVerifyCode:
      return 15;
    case ResultCode::kUnknownError:
    case ResultCode::kInvalidProject:
    case ResultCode::kInvalidTimestamp:
    case ResultCode::kInvalidMachineId:
      return 5;
    case ResultCode::kAccountSuspended:
    case ResultCode::kTooManyDevice:
    case ResultCode::kSessionLimit:
    case ResultCode::kInvalidCloudFunction:
    case ResultCode::kCallException:
    case ResultCode::kAccountAlreadyExist:
    case ResultCode::kInvalidVerifyCodeType:
      break;
    case ResultCode::kAccountBalanceNotEnough:
    case ResultCode::kExtraDataTooLong:
    case ResultCode::kChargeTypeOrSessionLimitNotMatch:
    case ResultCode::kKeyCardNotExistOrUsed:
      break;
    }
  return 1;
}

void ApiWafMiddleware::UpdateScore(const std::string &ip,const drogon::HttpResponsePtr& res) {
  auto body = res->getJsonObject();
  if(body) {
    auto code = static_cast<ResultCode>( body->get("code",0).asUInt());
    auto score = GetScore(code);
    if(score > 0) {
      adaptive_blacklisting_service_->AddScore(ip,score);
    }
  }
}

