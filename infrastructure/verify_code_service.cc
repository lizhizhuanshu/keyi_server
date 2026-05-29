#include "verify_code_service.h"
#include "keyi_config.h"
#include "utils.h"

#include "../plugins/SMTPMail.h"
#include <cassert>
#include <cstdint>
#include <drogon/HttpAppFramework.h>
#include <trantor/utils/Logger.h>

void VerifyCodeService::SendVerifyCode(const std::string &to,
  const std::string &code,
  VerifyCodeType type,
  const std::string &project_name)
{
  std::string subject;  
  switch (type) {
    case VerifyCodeType::kRegister:
      subject = "正在注册 "+project_name+" 账号";
      break;
    case VerifyCodeType::kResetPassword:
      subject = "正在重置 "+project_name+" 密码";
      break;
    default:
      assert(false);
  }
  auto &smtp = drogon::app().getCustomConfig()["smtp"];
  auto client = drogon::app().getPlugin<SMTPMail>();
  auto r = client->sendEmail(
    smtp["server"].asString(),
    smtp["port"].asUInt(),
    smtp["from"].asString(),
    to,
    subject,
    "您的验证码是：" + code,
    smtp["user"].asString(),
    smtp["passwd"].asString(),
    false,
    project_name,
    ([](const std::string& r){
      LOG_DEBUG << r;
    })
  );
}

bool VerifyCodeService::SendRegisterVerifyCode(const std::string &email,const std::string &project_name,uint32_t id) {
  return SendVerifyCode(email, VerifyCodeType::kRegister,project_name,id);
}

bool VerifyCodeService::VerifyResetPasswordVerifyCode(const std::string &email, uint16_t code,uint32_t id) {
  return VerifyTypeCode(email, code, VerifyCodeType::kResetPassword,id);
}

bool VerifyCodeService::VerifyTypeCode(const std::string &to, uint16_t code, VerifyCodeType type,uint32_t id) {
  auto now_time = GetNowTime();
  std::shared_lock lock(verify_codes_mutex_);
  auto it = verify_codes_.find(to);
  if (it == verify_codes_.end()) {
    LOG_TRACE<< "verify code not found  "<<to;
    return false;
  }
  if (it->second.id != id) {
    LOG_TRACE<< "verify code id error  "<<to;
    return false;
  }
  if (it->second.type != type) {
    LOG_TRACE<< "verify code type error  "<<to;
    return false;
  }
  if (it->second.send_time + kVerifyCodeExpireTime < now_time) {
    LOG_TRACE<< "verify code expired  "<<to;
    return false;
  }
  if (it->second.code == code) {
    verify_codes_.erase(it);
    return true;
  }
  LOG_TRACE<< "verify code error  "<<to<<" "<<code<<" "<<it->second.code;
  return false;
}

bool VerifyCodeService::VerifyRegisterVerifyCode(const std::string &email, uint16_t code,uint32_t id) {
  return VerifyTypeCode(email, code, VerifyCodeType::kRegister,id);
}

void VerifyCodeService::CleanExpiredVerifyCodes() {
  auto now_time = GetNowTime();
  std::unique_lock lock(verify_codes_mutex_);
  for (auto it = verify_codes_.begin(); it != verify_codes_.end();) {
    if (it->second.send_time + kVerifyCodeExpireTime < now_time) {
      it = verify_codes_.erase(it);
    } else {
      ++it;
    }
  }
}

bool VerifyCodeService::SendResetPasswordVerifyCode(const std::string &email,const std::string &project_name,uint32_t id) {
  return SendVerifyCode(email, VerifyCodeType::kResetPassword,project_name,id);
}

bool VerifyCodeService::SendVerifyCode(const std::string &to, 
  VerifyCodeType type,const std::string &project_name,uint32_t id) 
{
  auto code_str = GenerateToken(4,0);
  auto code = static_cast<uint16_t>(std::stoul(code_str));
  auto now_time = GetNowTime();
  bool should_send = false;
  {
    std::unique_lock lock(verify_codes_mutex_);
    auto it = verify_codes_.emplace(to, VerifyCode{type,code, now_time,id});
    if (!it.second) {
      if (it.first->second.send_time + kVerifyCodeExpireTime < now_time && it.first->second.type == type) {
        it.first->second.code = code;
        it.first->second.send_time = now_time;
        should_send = true;
      }
    }else{
      should_send = true;
    }
  }
  if (should_send) {
    SendVerifyCode(to, code_str, type,project_name);
    return true;
  }
  return false;
}


void VerifyCodeService::StopAutoCleanVerifyCodeTask(){
  if (timer_id_ != 0) {
    drogon::app().getLoop()->invalidateTimer(timer_id_);
    timer_id_ = 0;
  }
}

void VerifyCodeService::StartAutoCleanVerifyCodeTask(uint32_t interval,uint32_t expired_time){
  assert(timer_id_ == 0);
  expired_time_ = expired_time;
  timer_id_ = drogon::app().getLoop()->runEvery(
    interval,
    [this] { CleanExpiredVerifyCodes(); });
}

