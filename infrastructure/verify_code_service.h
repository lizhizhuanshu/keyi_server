#pragma once

#include<drogon/plugins/Plugin.h>
#include<drogon/utils/coroutine.h>
#include <shared_mutex>

class VerifyCodeService {

  enum class VerifyCodeType {
    kRegister,
    kResetPassword,
  };
  struct VerifyCode {
    VerifyCodeType type;
    uint16_t code;
    uint32_t send_time;
    uint32_t id;
  };
 public:
  bool SendRegisterVerifyCode(const std::string &email,const std::string &project_name = "科益网络验证",uint32_t id = 0);
  bool VerifyRegisterVerifyCode(const std::string &email, uint16_t code,uint32_t id = 0);
  bool SendResetPasswordVerifyCode(const std::string &email,const std::string &project_name = "科益网络验证",uint32_t id = 0);
  bool VerifyResetPasswordVerifyCode(const std::string &email, uint16_t code,uint32_t id = 0);
  void StartAutoCleanVerifyCodeTask(uint32_t interval,uint32_t expired_time);
  void StopAutoCleanVerifyCodeTask();
 private:
  void CleanExpiredVerifyCodes();
  bool VerifyTypeCode(const std::string &to, uint16_t code, VerifyCodeType type,uint32_t id = 0);
  bool SendVerifyCode(const std::string &to, VerifyCodeType type,const std::string &project_name,uint32_t id = 0);
  static void SendVerifyCode(const std::string &to, const std::string &code, VerifyCodeType type,const std::string &project_name);
  std::unordered_map<std::string, VerifyCode> verify_codes_;
  std::shared_mutex verify_codes_mutex_;
  trantor::TimerId timer_id_ = 0;
  uint32_t expired_time_ = 0;
};
