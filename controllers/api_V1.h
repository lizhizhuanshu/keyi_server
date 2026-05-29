#pragma once

#include "net_authorization_service.h"

#include <drogon/HttpController.h>
#include <trantor/net/EventLoop.h>


namespace api
{
class V1 : public drogon::HttpController<V1> //NOLINT
{
 public:
  METHOD_LIST_BEGIN
  METHOD_ADD(V1::Login, "/login", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::Tick, "/tick", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::Logout, "/logout", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::GetValue, "/get_value", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::SetValue, "/set_value", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::CallMethod, "/call", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::SendVerifyCode, "/send_verify_code", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::RegisterAccount, "/register_account", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::ResetPassword, "/reset_password", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::ChangePassword, "/change_password", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::Recharge, "/recharge", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::SetExtraData, "/set_config", drogon::Post,"ApiWafMiddleware");
  METHOD_ADD(V1::GetExtraData, "/get_config", drogon::Post,"ApiWafMiddleware");

  METHOD_LIST_END
  V1();

  drogon::Task<> Login(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> Tick(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> Logout(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  void SetValue(const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback);
  void GetValue(const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback);
  drogon::Task<> CallMethod(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> SendVerifyCode(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> RegisterAccount(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> ResetPassword(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> ChangePassword(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> Recharge(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> SetExtraData(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> GetExtraData(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
 private:
  NetAuthorizationService* auth_service;
};
}// namespace api
