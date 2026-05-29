#pragma once
#include "cloud_function.h"

#include "lua_state.h"

class CommonCloudFunction : public CloudFunction {
  static constexpr uint32_t kProjectSpace = 8;
  static constexpr uint32_t kMemoryLimit = 1024 * 1024*10;
  static constexpr uint32_t kInstructionLimit = 1000000;
  static constexpr const char * kEnvArgsKey = "env";
 public:
  CommonCloudFunction();
  bool Init();
  Result Call(uint32_t cloud_computing_id,const std::string &method,
    ValueTable &env,const Json::Value &args,Json::Value &ret) override;
  bool HasCloudFunctionOrSpace(uint32_t cloud_computing_id) override;
  bool HasCloudFunction(uint32_t cloud_computing_id) override;
  bool AddCloudFunction(uint32_t cloud_computing_id,const std::string &code) override;
  bool ClearCloudFunction() override;

 private:
  static int AddProjectFunction_(lua_State *L);
  static int CallFunction(lua_State *L);
  int GetSpaceIndex();
  LuaState lua_state_;
  std::array<uint32_t, kProjectSpace> projects_id_{};
};

