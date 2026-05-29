#include "api_V1.h"

#include "end_user_repository.h"
#include "keyi_config.h"
#include "result_code.h"
#include "service_manager.h"
#include "utils.h"
#include "verify_code_service.h"
#include <cstdint>
#include <drogon/HttpAppFramework.h>
#include <json/value.h>
#include <trantor/utils/Logger.h>

namespace api {

V1::V1() : auth_service(ServiceManager::GetInstance().GetService<NetAuthorizationService>()){
}

static void SendResponse(std::function<void(const drogon::HttpResponsePtr &)> &callback,
  ResultCode code)
{
  Json::Value ret;
  ret["code"] = static_cast<int>(code);
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
}


drogon::Task<> V1::Login(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto username = (*json)["username"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto machine_id = (*json)["machineId"].asString();
  auto timestamp = (*json)["timestamp"].asInt64();
  std::string password;
  if ((*json)["password"].isString()) {
    password = (*json)["password"].asString();
  }
  
  int64_t now_time = GetNowTime();
  const auto &ip = req->peerAddr().toIp();
  Json::Value ret(Json::objectValue);
  if (std::abs(now_time - timestamp) <= 15) { // 发现有些设备时间戳不准确，所以放宽到15秒
    auto result = co_await auth_service->Login(secret_id, secret_key, project_id, 
      username, password, machine_id);
    ret["code"] = static_cast<int>(result.result);
    if (result.result == ResultCode::kSuccess) {
      ret["sessionToken"] = result.session_token;
      ret["nextKey"] = result.session_key;
      ret["notice"] = result.notice;
      ret["data"] = result.data;
      ret["balance"] = result.balance;
      ret["chargeType"] = static_cast<int>(result.charge_type);
      LOG_INFO << secret_id << " " << "login success";
    }else {
      LOG_WARN << secret_id << " " << "login failed";
    }
  } else {
    ret["code"] = static_cast<int>(ResultCode::kInvalidTimestamp);
    LOG_WARN << secret_id << " " << "timestamp too old";
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> V1::Tick(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto session_key = (*json)["key"].asString();
  auto result = auth_service->Tick(secret_id,secret_key, session_token,session_key);
  Json::Value ret;
  ret["code"] = static_cast<int>(result);
  if (result == ResultCode::kSuccess) {
    ret["nextKey"] = session_key; 
    LOG_INFO << "tick success" << " " << secret_id;
  }else {
    LOG_INFO << "tick failed " << " " << secret_id << " " << static_cast<int>(result);
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

drogon::Task<> V1::Logout(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto session_key = (*json)["key"].asString();
  auto r = auth_service->Logout(secret_id,secret_key, session_token, session_key);
  Json::Value ret;
  ret["code"] = static_cast<int>(r);
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}

void V1::SetValue(const drogon::HttpRequestPtr &req,
  std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto data = (*json)["data"];
  auto r = auth_service->SetValue(secret_id,secret_key, session_token,data);
  Json::Value ret;
  ret["code"] = static_cast<int>(r);
  
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
}

void V1::GetValue(const drogon::HttpRequestPtr &req,
  std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto keys = (*json)["keys"];
  Json::Value data;
  auto r = auth_service->GetValue(secret_id,secret_key, session_token,keys,data);
  Json::Value ret;
  ret["code"] = static_cast<int>(r);
  if (r == ResultCode::kSuccess) {
    ret["values"] = data;
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
}

drogon::Task<> V1::CallMethod(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto method_name = (*json)["method"].asString();
  auto args = (*json)["args"];
  Json::Value ret;
  auto code = co_await auth_service->CallFunction(secret_id,secret_key, session_token,method_name,args,ret);
  Json::Value res;
  res["code"] = static_cast<int>(code);
  res["data"] = ret;
  LOG_INFO << "call method " << " " << secret_id << " method: " << method_name <<" code: "<< static_cast<int>(code) << " ret: " << ret.toStyledString();
  auto http_res = drogon::HttpResponse::newHttpJsonResponse(res);
  callback(http_res);
  co_return;
}

drogon::Task<> V1::SendVerifyCode(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto email = (*json)["email"].asString();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto type = (*json)["type"].asUInt();
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = co_await user_repository->FindBySecretId(secret_id, secret_key);
  if (user == nullptr) {
    SendResponse(callback,ResultCode::kInvalidSecretIdOrKey);
    co_return;
  }
  auto project_repository = ServiceManager::GetInstance().GetService<ProjectRepository>();
  auto project = co_await project_repository->FindProjectById(
    project_id,user->get_id());
  if (project == nullptr) {
    SendResponse(callback,ResultCode::kInvalidProject);
    co_return;
  }
  auto verify_code_service = ServiceManager::GetInstance().GetService<VerifyCodeService>();
  bool result = false;
  if (type == 1) {
    result = verify_code_service->SendRegisterVerifyCode(email,project->get_name(),project_id);
  } else if (type == 2) {
    result = verify_code_service->SendResetPasswordVerifyCode(email,project->get_name(),project_id);
  } else {
    SendResponse(callback,ResultCode::kInvalidVerifyCodeType);
    co_return;
  }
  SendResponse(callback,result ? ResultCode::kSuccess : ResultCode::kUnknownError);
  co_return;
}


drogon::Task<> V1::RegisterAccount(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto email = (*json)["email"].asString();
  auto password = (*json)["password"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto nickname = (*json)["nickname"].asString();
  auto verify_code = (*json)["verifyCode"].asInt();
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = co_await user_repository->FindBySecretId(secret_id, secret_key);
  if (user == nullptr) {
    SendResponse(callback,ResultCode::kInvalidSecretIdOrKey);
    co_return;
  }
  auto project_repository = ServiceManager::GetInstance().GetService<ProjectRepository>();
  auto project = co_await project_repository->FindProjectById(
    project_id,user->get_id());
  if (project == nullptr) {
    SendResponse(callback,ResultCode::kInvalidProject);
    co_return;
  }
  auto verify_code_service = ServiceManager::GetInstance().GetService<VerifyCodeService>();
  auto result = verify_code_service->VerifyRegisterVerifyCode(email,verify_code,project_id);
  if (!result) {
    SendResponse(callback,ResultCode::kInvalidVerifyCode);
    co_return;
  }
  auto end_user_repository = ServiceManager::GetInstance().GetService<EndUserRepository>();
  uint32_t account_id = 0;
  result = co_await end_user_repository->Create(email,EndUser::PasswordHash(password),nickname,project_id,user->get_id(),project->get_account_init_mould_id());
  SendResponse(callback,result ? ResultCode::kSuccess : ResultCode::kAccountAlreadyExist);
  co_return;
}

drogon::Task<> V1::ResetPassword(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto email = (*json)["email"].asString();
  auto password = (*json)["password"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto verify_code = (*json)["verifyCode"].asInt();
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = co_await user_repository->FindBySecretId(secret_id, secret_key);
  if (user == nullptr) {
    SendResponse(callback,ResultCode::kInvalidSecretIdOrKey);
    co_return;
  }
  auto project_repository = ServiceManager::GetInstance().GetService<ProjectRepository>();
  auto project = co_await project_repository->FindProjectById(
    project_id,user->get_id());
  if (project == nullptr) {
    SendResponse(callback,ResultCode::kInvalidProject);
    co_return;
  }
  auto verify_code_service = ServiceManager::GetInstance().GetService<VerifyCodeService>();
  auto result = verify_code_service->VerifyResetPasswordVerifyCode(email,verify_code,project_id);
  if (!result) {
    SendResponse(callback,ResultCode::kInvalidVerifyCode);
    co_return;
  }
  auto account_repository = ServiceManager::GetInstance().GetService<EndUserRepository>();
  result = co_await account_repository->UpdatePassword(email,project_id,user->get_id(),EndUser::PasswordHash(password));
  if (result) {
    user->RemoveEndUser(project_id,email);
  }
  SendResponse(callback,result ? ResultCode::kSuccess : ResultCode::kUnknownError);
  co_return;
}

drogon::Task<> V1::ChangePassword(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto email = (*json)["email"].asString();
  auto password = (*json)["password"].asString();
  auto new_password = (*json)["newPassword"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = co_await user_repository->FindBySecretId(secret_id, secret_key);
  if (user == nullptr) {
    SendResponse(callback,ResultCode::kInvalidSecretIdOrKey);
    co_return;
  }
  auto account_repository = ServiceManager::GetInstance().GetService<EndUserRepository>();
  auto account = co_await account_repository->FindByUserName(email,project_id,user->get_id());
  if (account == nullptr) {
    SendResponse(callback,ResultCode::kInvalidAccountOrPassword);
    co_return;
  }
  if (!account->VerifyPassword(password)) {
    SendResponse(callback,ResultCode::kInvalidAccountOrPassword);
    co_return;
  }
  auto result = co_await account_repository->UpdatePassword(
    email,project_id,user->get_id(),
    EndUser::PasswordHash(new_password)
  );
  if (result) {
    user->RemoveEndUser(account->get_id());
  }
  SendResponse(callback,result ? ResultCode::kSuccess : ResultCode::kUnknownError);
  co_return;
}

static ResultCode RechargeCodeToResultCode(EndUserRepository::RechargeCode code) {
  switch (code) {
    case EndUserRepository::RechargeCode::kRecharge:
    case EndUserRepository::RechargeCode::kReplace:
      return ResultCode::kSuccess;
    case EndUserRepository::RechargeCode::kUnknownError:
      return ResultCode::kUnknownError;
    case EndUserRepository::RechargeCode::kChargeTypeOrSessionLimitNotMatch:
      return ResultCode::kChargeTypeOrSessionLimitNotMatch;
    case EndUserRepository::RechargeCode::kKeyCardNotExistOrUsed:
      return ResultCode::kKeyCardNotExistOrUsed;
    case EndUserRepository::RechargeCode::kAccountNotExist:
      return ResultCode::kInvalidAccountOrPassword;
  }
  return ResultCode::kUnknownError;
}

drogon::Task<> V1::Recharge(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto project_id = (*json)["projectId"].asUInt();
  auto email = (*json)["account"].asString();
  auto key_card_code = (*json)["keyCode"].asString();
  auto force_replace = (*json)["forceReplace"].asBool();
  auto user_repository = ServiceManager::GetInstance().GetService<UserRepository>();
  auto user = co_await user_repository->FindBySecretId(secret_id, secret_key);
  if (user == nullptr) {
    SendResponse(callback,ResultCode::kInvalidSecretIdOrKey);
    co_return;
  }
  auto account_repository = ServiceManager::GetInstance().GetService<EndUserRepository>();
  auto result = co_await account_repository->Recharge(user->get_id(),project_id,email,key_card_code,force_replace);
  if (result.code == EndUserRepository::RechargeCode::kRecharge) {
    auto account = user->FindEndUser(project_id,email);
    if (account != nullptr) {
      account->Recharge(result.amount);
    }
  } else if (result.code == EndUserRepository::RechargeCode::kReplace) {
    user->RemoveEndUser(project_id,email);
  }
  SendResponse(callback,RechargeCodeToResultCode(result.code));
  co_return;
}

drogon::Task<> V1::SetExtraData(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  auto data = (*json)["data"].asString();
  if (data.size() > kExtraDataMaxLength) {
    SendResponse(callback,ResultCode::kExtraDataTooLong);
    co_return;
  }
  auto r = co_await auth_service->SetExtraData(secret_id,secret_key,session_token,data);
  Json::Value ret;
  ret["code"] = static_cast<int>(r);
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
}


drogon::Task<> V1::GetExtraData(drogon::HttpRequestPtr req,
  std::function<void(const drogon::HttpResponsePtr &)> callback) {
  auto json = req->getJsonObject();
  auto secret_id = (*json)["secretId"].asString();
  auto secret_key = (*json)["secretKey"].asString();
  auto session_token = (*json)["sessionToken"].asString();
  std::string data;
  auto r = co_await auth_service->GetExtraData(secret_id,secret_key,session_token,data);
  Json::Value ret;
  ret["code"] = static_cast<int>(r);
  if (r == ResultCode::kSuccess) {
    ret["data"] = data;
  }
  auto res = drogon::HttpResponse::newHttpJsonResponse(ret);
  callback(res);
  co_return;
} 

}// namespace api
