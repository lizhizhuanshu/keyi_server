#pragma once
#include <memory>

class Project {
 public:
  Project(uint32_t id, std::string name, std::string notice,std::string data,
      uint32_t cloud_computing_id, uint32_t account_init_mould_id)
      :id_(id), name_(std::move(name)),
      notice_(std::move(notice)), data_(std::move(data)),
      cloud_computing_id_(cloud_computing_id),
      account_init_mould_id_(account_init_mould_id) {
  }
  const std::string &get_name() {
    return name_;
  }
  const std::string &get_notice() {
    return notice_;
  }

  const std::string &get_data() {
    return data_;
  }
  [[nodiscard]] uint32_t get_cloud_computing_id() const {
    return cloud_computing_id_;
  }
  [[nodiscard]] uint32_t get_account_init_mould_id() const {
    return account_init_mould_id_;
  }
 private:
  uint32_t id_;
  std::string name_;
  std::string notice_;
  std::string data_;
  uint32_t cloud_computing_id_;
  uint32_t account_init_mould_id_;
};

using ProjectPtr = std::shared_ptr<Project>;