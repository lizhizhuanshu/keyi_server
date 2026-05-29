#pragma once
#include "cloud_function.h"



class CommonCloudFunctionFactory : public CloudFunctionFactory {
 public:
  CloudFunctionPtr Create() override;
  void Destroy(CloudFunctionPtr &cloud_function) override;
 private:
  std::vector<CloudFunctionPtr> cloud_functions_;
  std::mutex mutex_;
};

