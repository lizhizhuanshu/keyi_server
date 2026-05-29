#include "lua_state.h"
#include "domain/value_table.h"
#include "utils.h"
#include <trantor/utils/Logger.h>

LuaState::LuaState(uint32_t memory_limit, uint32_t instruction_limit, uint32_t time_limit) : L_(nullptr),
  memory_sum_(0),
  instruction_sum_(0),
  start_time_(0),
  memory_limit_(memory_limit),
  instruction_limit_(instruction_limit),
  time_limit_(time_limit) 
{
}

void LuaState::Hook(lua_State *L,lua_Debug * /*ar*/) {
  auto *self = (*(LuaState**)lua_getextraspace(L));
  self->instruction_sum_ += 10;
  if (self->instruction_sum_ > self->instruction_limit_) {
    luaL_error(L,"instruction limit");
  }
  auto now_time = GetNowTime();
  if (now_time - self->start_time_ > self->time_limit_) {
    luaL_error(L,"time limit");
  }
}

void* LuaState::LuaAlloc(void *ud,void *ptr,size_t osize,size_t nsize) {
  auto *self = static_cast<LuaState*>(ud);
  if (nsize == 0) {
    free(ptr);
    self->memory_sum_ -= osize;
    return nullptr;
  }
  if (self->memory_sum_ + nsize > self->memory_limit_) {
    return nullptr;
  }
  auto new_ptr = realloc(ptr,nsize);
  if (new_ptr != nullptr) {
    self->memory_sum_ += nsize - osize;
  }
  return new_ptr;
}

static void setNil(lua_State *L,int index,const char* key) {
  if (index < 0) {
    index = lua_absindex(L,index);
  }
  lua_pushnil(L);
  lua_setfield(L,index,key);
}

static int mRequire(lua_State *L) {
  lua_rawget(L,lua_upvalueindex(1));
  return 1;
}

static int PushEnvValue(lua_State *L,const ValueTable::Value &value) {
  switch (static_cast<ValueTable::ValueType>(value.index())) {
  case ValueTable::ValueType::kNull:
    lua_pushnil(L);
    break;
  case ValueTable::ValueType::kBoolean:
    lua_pushboolean(L, std::get<bool>(value));
    break;
  case ValueTable::ValueType::kInt:
    lua_pushinteger(L, std::get<int64_t>(value));
    break;
  case ValueTable::ValueType::kDouble:
    lua_pushnumber(L, std::get<double>(value));
    break;
  case ValueTable::ValueType::kString:
    lua_pushstring(L, std::get<std::string>(value).c_str());
    break;
  }
  return 1;
}

static int GetEnvValue(lua_State *L) {
  auto env = (*(ValueTable**)lua_touserdata(L, 1));
  size_t len = 0;
  const char *key = lua_tolstring(L, 2, &len);
  if (len == 0) return 0;
  std::string_view key_view(key, len);
  ValueTable::Value ret;
  if (env->GetValue(key_view, ret)) {
    PushEnvValue(L, ret);
  } else {
    lua_pushnil(L);
  }
  return 1;
}

static int SetEnvValue(lua_State *L) {
  auto env = (*(ValueTable**)lua_touserdata(L, 1));
  size_t len = 0;
  const char *key = lua_tolstring(L, 2, &len);
  if (len == 0) return 0;
  std::string_view key_view(key, len);
  ValueTable::Value value;
  switch (lua_type(L,3)) 
  {
  case LUA_TNIL:
    env->DeleteValue(key_view);
    break;
  case LUA_TBOOLEAN:
    env->SetValue(key_view,(bool)lua_toboolean(L,3));
    break;
  case LUA_TNUMBER:{
    if (lua_isinteger(L,3)) {
      env->SetValue(key_view,(int64_t)lua_tointeger(L,3));
    } else {
      env->SetValue(key_view,(double)lua_tonumber(L,3));
    }
    break;
  }
  case LUA_TSTRING: {
    size_t len = 0;
    const char *str = lua_tolstring(L,3,&len);
    env->SetValue(key_view,std::string_view(str,len));
    break;
  } 
  default:
    return 0;
  }
  return 0;
}

int LuaState::LuaInit(lua_State *L) {
  luaL_requiref(L,"base",luaopen_base,1);
  lua_pushglobaltable(L);
  lua_setonlyread(L,-1,1);

  const char* global_ignore[] = {
    "collectgarbage",
    "dofile",
    "getmetatable",
    "load",
    "loadfile",
    "rawget",
    "rawset",
    "setmetatable",
    "print"
  };
  for (const auto& key : global_ignore) {
    setNil(L,-1,key);
  }
  lua_settop(L,0);

  //重载require
  luaL_requiref(L,"package",luaopen_package,0);
  lua_setonlyread(L,-1,1);
  lua_getfield(L,-1,"loaded");
  setNil(L,-1,"package");
  lua_pushcclosure(L,mRequire,1);
  lua_setglobal(L,"require");
  lua_pop(L,1); 

  luaL_requiref(L,"string",luaopen_string,1);
  lua_setonlyread(L,-1,1);
  lua_pop(L,1);

  luaL_requiref(L,"math",luaopen_math,1);
  lua_setonlyread(L,-1,1);
  lua_pop(L,1);

  luaL_requiref(L,"utf8",luaopen_utf8,1);
  lua_setonlyread(L,-1,1);
  lua_pop(L,1);

  luaL_requiref(L,"os",luaopen_os,1);
  lua_setonlyread(L,-1,1);
  setNil(L,-1,"execute");
  setNil(L,-1,"exit");
  setNil(L,-1,"getenv");
  setNil(L,-1,"remove");
  setNil(L,-1,"setlocale");
  setNil(L,-1,"tmpname");
  lua_pop(L,1);

  luaL_requiref(L,"table",luaopen_table,1);
  lua_setonlyread(L,-1,1);
  lua_pop(L,1);

  luaL_requiref(L,"coroutine",luaopen_coroutine,1);
  lua_setonlyread(L,-1,1);
  lua_pop(L,1);

  if (luaL_newmetatable(L,kEnvArgsMetatableKey)) {
    luaL_Reg methods[] = {
      {"__index",GetEnvValue},
      {"__newindex",SetEnvValue},
      {nullptr,nullptr}
    };
    luaL_setfuncs(L,methods,0);
  }
  lua_pop(L,1);
  LOG_TRACE<<"lua init";
  return 0;
}

bool LuaState::Init() {
  assert(L_ == nullptr);
  L_ = lua_newstate(LuaAlloc,this,GetNowTime());
  (*(void**)lua_getextraspace(L_)) = this;
  lua_pushcfunction(L_,LuaInit);
  auto r = lua_pcall(L_,0,0,0);
  if (r != LUA_OK) {
    LOG_ERROR << "lua init error: " << lua_tostring(L_,-1);
    lua_close(L_);
    L_ = nullptr;
    return false;
  }
  // lua_sethook(L_,Hook,LUA_MASKCOUNT,10);
  lua_pushglobaltable(L_);
  LOG_TRACE<<"global    "<<lua_topointer(L_, -1);
  lua_pop(L_,1);
  return true;
}

LuaState::~LuaState() {
  if (L_ != nullptr) {
    lua_close(L_);
  }
}

