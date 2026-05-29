#pragma once
#include "cloud_computing_repository.h"
#include "value_table.h"

class CommonCloudComputingRepository:public CloudComputingRepository{
 public:
  CommonCloudComputingRepository() = default;
  drogon::Task<CloudComputingPtr> Find(uint32_t cloud_computing_id) override;
};