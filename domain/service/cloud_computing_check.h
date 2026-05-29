#pragma once

#include <string_view>
class CloudComputingCheck {
 public:
  enum CheckCodeResult {
    kSuccess,
    kCommonError,
    kFatalError
  };
  virtual ~CloudComputingCheck() = default;
  CloudComputingCheck() = default;
  CloudComputingCheck(const CloudComputingCheck&) = delete;
  CloudComputingCheck& operator=(const CloudComputingCheck&) = delete;
  CloudComputingCheck(CloudComputingCheck&&) = delete;
  CloudComputingCheck& operator=(CloudComputingCheck&&) = delete;
  virtual CheckCodeResult CheckCode(const std::string_view& code,std::string &error) = 0;
  virtual bool CheckEnv(const std::string_view& env,std::string &error) = 0;
};
