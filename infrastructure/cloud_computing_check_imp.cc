#include "cloud_computing_check_imp.h"

#include <cassert>
#include <json/json.h>

static constexpr uint32_t kMemoryLimit = 1024 * 1024;
static constexpr uint32_t kInstructionLimit = 1000000;


CloudComputingCheckImp::CloudComputingCheckImp() : lua_state_(kMemoryLimit,kInstructionLimit,2) {
  auto r = lua_state_.Init();
  assert(r);
  lua_gc(lua_state_.GetLuaState(),LUA_GCSTOP,0);
}

static int CheckCode(lua_State *L) {
  auto *code = (std::string_view*)lua_touserdata(L,1);
  auto *result_code = (int*)lua_touserdata(L,2);
  auto r = luaL_loadbuffer(L,code->data(),code->size(),"cloud_computing");
  if(r != LUA_OK) {
    *result_code = r;
    return 1;
  }
  lua_call(L,0,1);
  lua_gc(L,LUA_GCRESTART,0);
  return 0;
}


CloudComputingCheckImp::CheckCodeResult CloudComputingCheckImp::CheckCode(const std::string_view& code,std::string &error) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto L = lua_state_.GetLuaState();
  lua_settop(L,0);
  lua_gc(L,LUA_GCCOLLECT,0);
  lua_state_.SetStartTime(GetNowTime());
  lua_state_.ClearInstructionSum();
  auto r = luaL_loadbuffer(L,code.data(),code.size(),"cloud_computing");
  if(r != LUA_OK) {
    error = lua_tostring(L,-1);
    lua_pop(L,1);
    return r == LUA_ERRSYNTAX ? CheckCodeResult::kCommonError:CheckCodeResult::kFatalError;
  }
  r = lua_pcall(L,0,1,0);
  if(r != LUA_OK) {
    error = lua_tostring(L,-1);
    lua_pop(L,1);
    if (r == LUA_ERRMEM || lua_state_.IsMemoryLimit() || lua_state_.IsInstructionLimit() || lua_state_.IsTimeLimit()) {
      return CheckCodeResult::kFatalError;
    }
    return CheckCodeResult::kCommonError;
  }
  if(!lua_istable(L,-1)) {
    error = "函数返回值必须是Table类型";
    lua_pop(L,1);
    return CheckCodeResult::kCommonError;
  }
  lua_pop(L,1);
  return CheckCodeResult::kSuccess;
}

bool CloudComputingCheckImp::CheckEnv(const std::string_view& env,std::string &error) {
  Json::Reader reader;
  Json::Value root;
  if(!reader.parse(env.data(),root)) {
    error = "解析JSON失败";
    return false;
  }
  if(!root.isObject()) {
    error = "不是有效的JSON对象";
    return false;
  }
  Json::Value value;
  for(const auto &key : root.getMemberNames()) {
    value = root[key];
    if(value.isArray() || value.isObject()) {
      error = "JSON对象的值中不能包含数组或对象";
      return false;
    }
  }
  return true;
}
