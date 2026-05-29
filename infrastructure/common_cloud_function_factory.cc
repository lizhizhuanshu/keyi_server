#include "common_cloud_function_factory.h"
#include "common_cloud_function.h"
#include "lua.hpp"
#include <cassert>



CloudFunctionPtr CommonCloudFunctionFactory::Create() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (cloud_functions_.empty()) {
    auto r = std::make_shared<CommonCloudFunction>();
    auto result = r->Init();
    assert(result);
    return r;
  }
  auto cloud_function = cloud_functions_.back();
  cloud_functions_.pop_back();
  return cloud_function;
}

void CommonCloudFunctionFactory::Destroy(CloudFunctionPtr &cloud_function) {
  std::lock_guard<std::mutex> lock(mutex_);
  cloud_functions_.emplace_back(cloud_function);
}
