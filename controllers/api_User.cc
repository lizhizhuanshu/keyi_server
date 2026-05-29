#include "api_User.h"
#include "utils.h"
#include "web_session_service.h"

#include <bcrypt.h>

#include "error_message.h"
#include "service_manager.h"
#include <drogon/HttpAppFramework.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/value.h>
#include <openssl/evp.h> 
namespace api{

User::User() : 
  verify_code_service_(ServiceManager::GetInstance().GetService<VerifyCodeService>()), 
  user_repository_(ServiceManager::GetInstance().GetService<UserRepository>()),
  web_session_service_(ServiceManager::GetInstance().GetService<WebSessionService>()) 
{
}

static bool IsAcceptEmail(const std::string& email) {
  std::regex pattern("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
  if(!std::regex_match(email,pattern)) {
    return false;
  }
  static const char* accept_email_list[] = {
    "@qq.com",
    "@163.com",
    "@126.com",
    "@gmail.com",
    "@outlook.com",
    "@icloud.com",
    "@autolua.com"
  };
  return std::ranges::any_of(accept_email_list, [&](const char* email_suffix) {
    return email.ends_with(email_suffix);
  });
}

drogon::Task<> User::SendRegisterVerifyCode(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["email"].asString();
  if (!IsAcceptEmail(email)) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, INVALID_EMAIL);
    co_return;
  }
  Json::Value ret;
  if (co_await user_repository_->HasUser(email)) {
    HttpResponseError(callback, drogon::HttpStatusCode::k409Conflict,USER_EXISTS);
  } else if (!verify_code_service_->SendRegisterVerifyCode(email)) {
    HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError, "send code failed");
  } else {
    callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::CT_NONE));
  }
  co_return;
}


static std::string BuildSecretIdHeader(const std::string&email) {
  std::string combined_string =  email + "adsdfjhytdfh4wgasgasdehh";
  unsigned char hash[EVP_MAX_MD_SIZE];
  unsigned int hash_len = 0;
  EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
  EVP_DigestInit(mdctx, EVP_sha256());
  EVP_DigestUpdate(mdctx, combined_string.c_str(), combined_string.size());
  EVP_DigestFinal(mdctx, reinterpret_cast<unsigned char*>(hash), &hash_len);
  EVP_MD_CTX_free(mdctx);
  std::stringstream ss;
  for (int i = 0; i < hash_len; i++) {
    ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
  }
  return ss.str().substr(0,10);
}

drogon::Task<> User::Register(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["username"].asString();
  auto code = (*json)["code"].asUInt();
  if (!IsAcceptEmail(email)) {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, INVALID_EMAIL);
    co_return;
  }
  if (verify_code_service_->VerifyRegisterVerifyCode(email, code)) {
    auto password = (*json)["password"].asString();
    auto nickname = (*json)["nickname"].asString();
    auto secret_id_header = BuildSecretIdHeader(email);
    auto secret_key = GenerateToken(24);
    auto password_hash = bcrypt::generateHash(password);
    int r = 0;
    while (true) {
      r = co_await user_repository_->InsertUser(email, password_hash,
        nickname, secret_id_header+GenerateToken(6), secret_key,
        ::User::Role::kUser);
      if (r == 0) {
        callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::CT_NONE));
        break;
      } 
      if (r == 1) {
        HttpResponseError(callback, drogon::HttpStatusCode::k409Conflict);
        break;
      }
    }
  } else {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, INVALID_CODE);
  }
  co_return;
}

drogon::Task<> User::RegisterAdmin(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  drogon::LocalHostFilter g;
  drogon::app().reloadSSLFiles();
  auto email = (*json)["username"].asString();
  auto password = (*json)["password"].asString();
  auto nickname = (*json)["nickname"].asString();
  auto secret_id_header = BuildSecretIdHeader(email);
  auto secret_key = GenerateToken(24);
  auto password_hash = bcrypt::generateHash(password);
  int r = 0;
  while (true) {
    r = co_await user_repository_->InsertUser(email, password_hash,
    nickname, secret_id_header+GenerateToken(6), secret_key,
     ::User::Role::kAdmin);
    if (r == 0) {
      break;
    } 
    if (r == 1) {
      HttpResponseError(callback, drogon::HttpStatusCode::k409Conflict,EMAIL_ALREADY_EXISTS);
      co_return;
    }
  }
  callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::CT_NONE));
  co_return;
}


drogon::Task<> User::Unregister(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto user_id = req->attributes()->get<uint32_t>("userId");
  auto user = co_await user_repository_->FindById(user_id);
  if (!user) {
    HttpResponseError(callback, drogon::HttpStatusCode::k404NotFound, DONOT_HAVE_USER);
  } else {
    auto json = req->getJsonObject();
    auto password = (*json)["password"].asString();
    if (user->VerifyPassword(password)) {
      auto r = co_await user_repository_->Remove(user_id);
      if (r) {
        Json::Value ret;
        ret["success"] = true;
        auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
        callback(res);
      } else {
        HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError, DONOT_HAVE_USER);
      }
    } else {
      HttpResponseError(callback, drogon::HttpStatusCode::k401Unauthorized, PASSWORD_ERROR);
    }
  }

  co_return;
}



drogon::Task<> User::Login(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["username"].asString();
  auto password = (*json)["password"].asString();
  auto user = co_await user_repository_->FindByEmail(email);
  Json::Value ret;
  if (!user || !user->VerifyPassword(password)) {
    HttpResponseError(callback, drogon::k401Unauthorized,ACCOUNT_OR_PASSWORD_ERROR);
  } else {
    ret["success"] = true;
    Json::Value data(Json::objectValue);
    data["username"] = user->get_email();
    data["nickname"] = user->get_nickname();
    data["secretId"] = user->get_secret_id();
    data["secretKey"] = user->get_secret_key();
    auto session = co_await web_session_service_->CreateSessionToken(user->get_id());
    data["accessToken"] = session.access_token;
    data["refreshToken"] = session.refresh_token;
    data["expires"] = ToExpires(session.expire_time);
    ret["data"] = data;
    auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
    callback(res);
  }
  co_return;
}

drogon::Task<> User::RefreshAccessToken(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto body = req->getJsonObject();;
  auto token = (*body)["refreshToken"].asString();
  if (token.empty()) {
    HttpResponseError(callback, drogon::HttpStatusCode::k401Unauthorized);
    co_return;
  }
  auto r =co_await web_session_service_->RefreshAccessToken(token);
  Json::Value ret;
  if (r.access_token.empty()) {
    HttpResponseError(callback, drogon::HttpStatusCode::k401Unauthorized);
  } else {
    ret["success"] = true;
    Json::Value data(Json::objectValue);
    data["accessToken"] = r.access_token;
    data["expires"] = ToExpires(r.expire_time);
    data["refreshToken"] = token;
    ret["data"] = data;
    auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
    callback(res);
  }
  co_return;
}

drogon::Task<> User::ExtendInfo(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto user_id = req->attributes()->get<uint32_t>("userId");
  auto user = co_await user_repository_->FindById(user_id);
  if (!user) {
    HttpResponseError(callback, drogon::k404NotFound,DONOT_HAVE_USER);
  } else {
    Json::Value ret(Json::objectValue);
    ret["secretId"] = user->get_secret_id();
    ret["secretKey"] = user->get_secret_key();
    ret["coin"] = user->get_coin();
    ret["sessionLimit"] = user->get_session_limit();
    ret["nowSessionCount"] = user->get_now_session_count();
    ret["todaySessionCount"] = user->get_today_session_count();
    ret["vipExpiredAt"] = user->get_vip_expired_at();
    auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
    callback(res);
  }
  co_return;
}

drogon::Task<> User::NowSessionCount(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto user_id = req->attributes()->get<uint32_t>("userId");
  auto user = co_await user_repository_->FindById(user_id);
  Json::Value ret;
  if (!user) {
    ret["nowSessionCount"] = 0;
  } else {
    ret["nowSessionCount"] = user->get_now_session_count();
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> User::SendResetPasswordVerifyCode(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["email"].asString();
  Json::Value ret;
  if (co_await user_repository_->HasUser(email)) {
    if (verify_code_service_->SendResetPasswordVerifyCode(email)) {
      callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::ContentType::CT_NONE));
    } else {
      HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError,SEND_VERIFY_CODE_ERROR);
    }
  } else {
    HttpResponseError(callback, drogon::k404NotFound,DONOT_HAVE_USER);
  }
  co_return;
}

drogon::Task<> User::ResetPassword(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["email"].asString();
  auto code = (*json)["code"].asUInt();
  Json::Value ret;
  if (verify_code_service_->VerifyResetPasswordVerifyCode(email, code)) {
    auto password = (*json)["password"].asString();
    auto user = co_await user_repository_->FindByEmail(email);
    user->ChangePassword(password);
    auto r = co_await user_repository_->UpdatePassword(email, user->get_password_hash());
    if (r) {
      callback(drogon::HttpResponse::newHttpResponse(drogon::k200OK,drogon::ContentType::CT_NONE));
    } else {
      HttpResponseError(callback, drogon::HttpStatusCode::k500InternalServerError, "update password failed");
    }
  } else {
    HttpResponseError(callback, drogon::HttpStatusCode::k400BadRequest, INVALID_CODE);
  }
  co_return;
}

}// namespace api