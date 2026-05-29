
#include "common_cloud_function.h"
#include "utils.h"
#include <algorithm>
#include <cassert>

#define COMPUTING_ID_ID_TO_INDEX(id) (LUA_RIDX_GLOBALS + 100 + (id))

struct CloudFunctionCallData {
  uint32_t cloud_computing_id; //NOLINT
  const std::string &method;//NOLINT
  ValueTable &env;//NOLINT
  const Json::Value &args;//NOLINT
  Json::Value &ret;//NOLINT
  CloudFunctionCallData(uint32_t cloud_computing_id,const std::string &method,
    ValueTable &env,const Json::Value &args,Json::Value &ret)
    : cloud_computing_id(cloud_computing_id), method(method), env(env), args(args), ret(ret) {}
};

CommonCloudFunction::CommonCloudFunction() : 
  lua_state_(kMemoryLimit,kInstructionLimit,2)
{
}

bool CommonCloudFunction::HasCloudFunctionOrSpace(uint32_t cloud_computing_id) {
  return std::ranges::any_of(projects_id_, [cloud_computing_id](unsigned int i) { 
    return i == cloud_computing_id || i == 0; 
  });
}


bool CommonCloudFunction::HasCloudFunction(uint32_t cloud_computing_id) {
  return std::ranges::any_of(projects_id_, [cloud_computing_id](unsigned int i) { 
    return i == cloud_computing_id; 
  });
}

int CommonCloudFunction::GetSpaceIndex() {
  auto index = std::ranges::find(projects_id_, 0);
  if (index) return static_cast<int>(*index);
  return -1;
}

int CommonCloudFunction::AddProjectFunction_(lua_State *L) {
  lua_call(L,0,1);
  luaL_checktype(L,-1,LUA_TTABLE);
  lua_setonlyread(L,-1,1);
  lua_rawseti(L,LUA_REGISTRYINDEX,lua_tointeger(L,1));
  return 0;
}

bool CommonCloudFunction::AddCloudFunction(uint32_t cloud_computing_id,const std::string &code) {
  auto index = GetSpaceIndex();
  if (index == -1) {
    LOG_ERROR << "add cloud function failed: index is -1";
    return false;
  }
  projects_id_[index] = cloud_computing_id;
  auto L = lua_state_.GetLuaState();
  lua_pushcfunction(L,AddProjectFunction_);
  lua_pushinteger(L,COMPUTING_ID_ID_TO_INDEX(cloud_computing_id));
  lua_state_.ClearInstructionSum();
  lua_state_.SetStartTime(GetNowTime());
  auto r = luaL_loadbuffer(L, code.data(), code.size(), "cloud_function");
  if (r != LUA_OK) {
    projects_id_[index] = 0;
    LOG_ERROR << "add cloud function failed: on load buffer " << cloud_computing_id << " " << lua_tostring(L,-1);
    lua_settop(L,0);
    return false;
  }
  r = lua_pcall(L, 2, 0, 0);
  if (r != LUA_OK) {
    projects_id_[index] = 0;
    LOG_ERROR << "add cloud function failed: on call " << cloud_computing_id << " " << lua_tostring(L,-1);
    lua_settop(L,0);
    return false;
  }
  lua_settop(L,0);
  return true;
}

bool CommonCloudFunction::ClearCloudFunction() {
  auto L = lua_state_.GetLuaState();
  std::ranges::for_each(projects_id_, [this,L](unsigned int &i) { 
    if (i != 0) {
      lua_pushnil(L);
      lua_rawseti(L,LUA_REGISTRYINDEX,COMPUTING_ID_ID_TO_INDEX(i));
    }
  });
  lua_settop(L,0);
  return true;
}

template<typename T>
static void PushPointer(lua_State *L,T &ptr) {
  auto data  = (T**)lua_newuserdata(L,sizeof(void*));
  *data = &ptr;
}

static Json::Value Lua2Json(lua_State *L,int index) {
  Json::Value ret;
  switch (lua_type(L,index)) {
  case LUA_TBOOLEAN:
    ret = lua_toboolean(L,index) != 0;
    break;
  case LUA_TNUMBER:
    if (lua_isinteger(L,index)) {
      ret = (int64_t)lua_tointeger(L,index);
    } else {
      ret = lua_tonumber(L,index);
    }
    break;
  case LUA_TSTRING:
    ret = std::string(lua_tostring(L,index));
    break;
  case LUA_TNIL:
  default:
    ret = Json::nullValue;
    break;
  }
  return ret;
}

static void PushJsonValue(lua_State *L,const Json::Value &value) {
  switch (value.type()) {
    case Json::nullValue:
      lua_pushnil(L);
      break;
    case Json::intValue:
      lua_pushinteger(L,value.asInt());
      break;
    case Json::uintValue:
      lua_pushinteger(L,value.asUInt());
      break;
    case Json::realValue:
      lua_pushnumber(L,value.asDouble());
      break;
    case Json::stringValue: {
      auto str = value.asString();
      lua_pushlstring(L,str.c_str(),str.size());
      break;
    }
    case Json::booleanValue:
      lua_pushboolean(L,value.asBool());
      break;
    case Json::arrayValue: {
      lua_createtable(L,value.size(),0);
      for (uint32_t i = 0; i < value.size(); ++i) {
        PushJsonValue(L,value[i]);
        lua_rawseti(L,-2,i+1);
      }
      break;
    }
    case Json::objectValue: {
      lua_createtable(L,0,value.size());
      for (const auto& key : value.getMemberNames()) {
        PushJsonValue(L,value[key]);
        lua_setfield(L,-2,key.c_str());
      }
      break;
    }
  }
}

static uint32_t PushArgs(lua_State *L,const Json::Value &args) {
  for (const auto & arg : args) {
    PushJsonValue(L,arg);
  }
  return args.size();
}


int CommonCloudFunction::CallFunction(lua_State *L) {
  auto data = reinterpret_cast<CloudFunctionCallData*>(lua_touserdata(L,1));
  PushPointer(L,data->env);
  luaL_setmetatable(L,LuaState::kEnvArgsMetatableKey);
  lua_setglobal(L,CommonCloudFunction::kEnvArgsKey);
  lua_rawgeti(L,LUA_REGISTRYINDEX,COMPUTING_ID_ID_TO_INDEX(data->cloud_computing_id));
  auto start_index = lua_gettop(L);
  lua_pushlstring(L,data->method.c_str(),data->method.size());
  lua_rawget(L,-2);
  auto args_count = PushArgs(L,data->args);
  lua_call(L,args_count,LUA_MULTRET);
  auto ret = lua_gettop(L);
  for (auto i = start_index + 1; i <= ret; ++i) {
    data->ret.append(Lua2Json(L,i));
  }
  lua_settop(L,0);
  return 0;
}




CloudFunction::Result CommonCloudFunction::Call(uint32_t cloud_computing_id,const std::string &method,
  ValueTable &env,const Json::Value &args,Json::Value &ret) 
{
  auto index = GetSpaceIndex();
  assert(index != -1);
  CloudFunctionCallData data(cloud_computing_id,method,env,args,ret);
  auto L = lua_state_.GetLuaState();
  lua_pushcfunction(L,CallFunction);
  lua_pushlightuserdata(L,&data);
  lua_state_.ClearInstructionSum();
  lua_state_.SetStartTime(GetNowTime());
  auto r = lua_pcall(L,1,0,0);
  if (r == LUA_OK) {
    return CloudFunction::Result::kSuccess;
  }
  ret = lua_isstring(L,-1) ? lua_tostring(L,-1) : "unknown error";
  lua_settop(L,0);
  if (r == LUA_ERRMEM) {
    return CloudFunction::Result::kMemoryLimit;
  }
  if (lua_state_.GetInstructionSum() > kInstructionLimit) {
    return CloudFunction::Result::kInstructionLimit;
  }
  if (GetNowTime() - lua_state_.GetStartTime() > 1) {
    return CloudFunction::Result::kTimeLimit;
  }
  return CloudFunction::Result::kRuntimeError;
}


bool CommonCloudFunction::Init() {
  auto result = lua_state_.Init();
  auto L = lua_state_.GetLuaState();
  lua_gc(L,LUA_GCGEN,20,100);
  return result;
}


