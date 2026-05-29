#pragma once
#include "value_table.h"
#include <json/value.h>

class CloudFunction {//NOLINT
 public:
  enum class Result:int {
    kSuccess = 0,
    kMemoryLimit = 1,
    kInstructionLimit = 2,
    kTimeLimit = 3,
    kRuntimeError = 4,
  };
  static const char* ResultToString(Result result) {
    switch (result) {
    case Result::kSuccess:
      return "success";
    case Result::kMemoryLimit:
      return "memory limit";
    case Result::kInstructionLimit:
      return "instruction limit";
    case Result::kTimeLimit:
      return "time limit";
    case Result::kRuntimeError:
      return "runtime error";
    }
    return "unknown error";
  }
  virtual ~CloudFunction() = default;
  virtual Result Call(uint32_t cloud_computing_id,const std::string &method,
    ValueTable &env,const Json::Value &args,Json::Value &ret) = 0;
  virtual bool HasCloudFunctionOrSpace(uint32_t cloud_computing_id) = 0;
  virtual bool HasCloudFunction(uint32_t cloud_computing_id) = 0;
  virtual bool AddCloudFunction(uint32_t cloud_computing_id,const std::string &code) = 0;
  virtual bool ClearCloudFunction() = 0;
};

using CloudFunctionPtr = std::shared_ptr<CloudFunction>;

class CloudFunctionFactory {//NOLINT
 public:
  virtual ~CloudFunctionFactory() = default;
  virtual CloudFunctionPtr Create() = 0;
  virtual void Destroy(CloudFunctionPtr &cloud_function) = 0;
};