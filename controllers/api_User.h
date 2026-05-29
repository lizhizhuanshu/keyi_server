#pragma once


#include "user_repository.h"
#include "verify_code_service.h"
#include "web_session_service.h"
#include <drogon/HttpController.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/LocalHostFilter.h>
#include <trantor/net/EventLoop.h>

namespace api
{
class User : public drogon::HttpController<User>//NOLINT
{
 public:
  User();

  METHOD_LIST_BEGIN
  METHOD_ADD(User::SendRegisterVerifyCode,"/register/code",drogon::Post,"WafMiddleware");
  METHOD_ADD(User::RegisterAdmin,"/register/admin",drogon::Post,"WafMiddleware","drogon::LocalHostFilter");
  METHOD_ADD(User::Register,"/register",drogon::Post,"WafMiddleware");
  METHOD_ADD(User::SendResetPasswordVerifyCode,"/password/reset/code",drogon::Post,"WafMiddleware");
  METHOD_ADD(User::ResetPassword,"/password/reset",drogon::Post,"WafMiddleware");
#ifdef _DEBUG
  METHOD_ADD(User::Unregister,"/unregister",drogon::Delete,"WafMiddleware","LoginFilter");
#endif
  METHOD_ADD(User::Login,"/login",drogon::Post,"WafMiddleware");
  METHOD_ADD(User::RefreshAccessToken,"/refresh",drogon::Post,"WafMiddleware");
  METHOD_ADD(User::ExtendInfo,"/info",drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_ADD(User::NowSessionCount,"/now_session_count",drogon::Get,"WafMiddleware","LoginFilter");
  METHOD_LIST_END
  
  drogon::Task<> SendRegisterVerifyCode(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> Register(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> RegisterAdmin(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> Unregister(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> Login(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> RefreshAccessToken(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

  drogon::Task<> ExtendInfo(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  
  drogon::Task<> NowSessionCount(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  

  drogon::Task<> SendResetPasswordVerifyCode(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);
  drogon::Task<> ResetPassword(drogon::HttpRequestPtr req,
    std::function<void(const drogon::HttpResponsePtr &)> callback);

 private:
  UserPtr FindUserByEmail(const std::string &email);


  VerifyCodeService* verify_code_service_;
  UserRepository * user_repository_;
  WebSessionService* web_session_service_;
};
} // namespace api
