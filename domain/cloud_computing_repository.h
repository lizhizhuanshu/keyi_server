
#pragma once

#include <drogon/drogon.h>


struct CloudComputing {
  uint32_t id;
  std::string name;
  std::string remark;
  std::string env;
  std::string code;
};

using CloudComputingPtr = std::shared_ptr<CloudComputing>;

class CloudComputingRepository {
 public:  
  CloudComputingRepository() = default;
  CloudComputingRepository(const CloudComputingRepository&) = delete;
  CloudComputingRepository& operator=(const CloudComputingRepository&) = delete;
  CloudComputingRepository(CloudComputingRepository&&) = delete;
  CloudComputingRepository& operator=(CloudComputingRepository&&) = delete; 
  virtual ~CloudComputingRepository() = default;
  virtual drogon::Task<CloudComputingPtr> Find(uint32_t cloud_computing_id) = 0;
};
