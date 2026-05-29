#pragma once
#include "service/cloud_computing_check.h"

#include "lua_state.h"
#include <mutex>

class CloudComputingCheckImp : public CloudComputingCheck {
 public:
  CloudComputingCheckImp();
  CheckCodeResult CheckCode(const std::string_view& code,std::string &error) override;
  bool CheckEnv(const std::string_view& env,std::string &error) override;
 private:
  LuaState lua_state_;
  std::mutex mutex_;
};
