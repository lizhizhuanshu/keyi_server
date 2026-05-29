#pragma once

#include "lua.hpp"
#include "utils.h"
#include <cstdint>

class LuaState {
 public:
  static constexpr const char * kEnvArgsMetatableKey = "cloud_function_env_args";
  LuaState(uint32_t memory_limit, uint32_t instruction_limit, uint32_t time_limit);
  ~LuaState();
  LuaState(const LuaState &) = delete;
  LuaState &operator=(const LuaState &) = delete;
  LuaState(LuaState &&) = delete;
  LuaState &operator=(LuaState &&) = delete;
  bool Init();
  [[nodiscard]] lua_State* GetLuaState() const {
    return L_;
  }
  [[nodiscard]] uint32_t GetMemorySum() const {
    return memory_sum_;
  }
  [[nodiscard]] uint32_t GetInstructionSum() const {
    return instruction_sum_;
  }
  void SetStartTime(uint32_t start_time) {
    start_time_ = start_time;
  }
  void SetMemoryLimit(uint32_t memory_limit) {
    memory_limit_ = memory_limit;
  }
  void SetInstructionLimit(uint32_t instruction_limit) {
    instruction_limit_ = instruction_limit;
  }
  void SetTimeLimit(uint32_t time_limit) {
    time_limit_ = time_limit;
  }
  void ClearInstructionSum() {
    instruction_sum_ = 0;
  }

  [[nodiscard]] uint32_t GetStartTime() const {
    return start_time_;
  }

  [[nodiscard]] bool IsMemoryLimit() const {
    return memory_sum_ > memory_limit_;
  }

  [[nodiscard]] bool IsInstructionLimit() const {
    return instruction_sum_ > instruction_limit_;
  }

  [[nodiscard]] bool IsTimeLimit() const {
    return GetNowTime() - start_time_ > time_limit_;
  }
 private:
  static void Hook(lua_State *L,lua_Debug *ar);
  static void* LuaAlloc(void *ud,void *ptr,size_t osize,size_t nsize);
  static int LuaInit(lua_State *L);
  lua_State * L_;
  uint32_t memory_sum_;
  uint32_t instruction_sum_;
  uint32_t start_time_;
  uint32_t memory_limit_;
  uint32_t instruction_limit_;
  uint32_t time_limit_;
};
