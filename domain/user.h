
#pragma once

#include "cloud_function.h"
#include "end_user.h"
#include "result_code.h"
#include "utils.h"
#include <atomic>
#include <cstdint>
#include <memory>
#include <shared_mutex>
#include <unordered_map>

class User {
  class EndUsesrIndex {
    uint32_t project_id;
    std::string username;
   public:
    EndUsesrIndex(uint32_t project_id,std::string username)
      : project_id(project_id),username(std::move(username)){}
    bool operator==(const EndUsesrIndex& other) const {
      return project_id == other.project_id && username == other.username;
    }
    [[nodiscard]] uint32_t get_project_id() const {
      return project_id;
    }
    [[nodiscard]] const std::string& get_username() const {
      return username;
    }
  };

  struct EndUserIndexHash {
    std::size_t operator()(const EndUsesrIndex& index) const {
      return std::hash<uint32_t>()(index.get_project_id()) ^ std::hash<std::string>()(index.get_username());
    }
  };

  class CloudFunctionInfo {
    CloudFunctionPtr cloud_function_;
    std::atomic_bool locked;
   public:
    ~CloudFunctionInfo()=default;
    explicit CloudFunctionInfo(CloudFunctionPtr cloud_function)
      : cloud_function_(std::move(cloud_function)),
        locked(false) {}
    CloudFunctionInfo(const CloudFunctionInfo& other)
      : cloud_function_(other.cloud_function_),
        locked(other.locked.load(std::memory_order_relaxed)) {}

    CloudFunctionInfo(CloudFunctionInfo&& other) noexcept
      : cloud_function_(std::move(other.cloud_function_)),
        locked(other.locked.load(std::memory_order_relaxed)) {}

    CloudFunctionInfo& operator=(const CloudFunctionInfo& other) {
      if (this != &other) {
        cloud_function_ = other.cloud_function_;
        locked.store(other.locked.load(std::memory_order_relaxed), std::memory_order_relaxed);
      }
      return *this;
    }

    CloudFunctionInfo& operator=(CloudFunctionInfo&& other) noexcept {
      if (this != &other) {
        cloud_function_ = std::move(other.cloud_function_);
        locked.store(other.locked.load(std::memory_order_relaxed), std::memory_order_relaxed);
      }
      return *this;
    }
    CloudFunctionPtr &GetCloudFunction() {
      return cloud_function_;
    }

    std::atomic_bool &GetLocked() {
      return locked;
    }

    bool TryLock() {
      bool expected = false;
      return locked.compare_exchange_strong(expected,true,std::memory_order_relaxed);
    }

    void Unlock() {
      locked.store(false,std::memory_order_relaxed);
    }
  };
 public:
  enum class Role:int {
    kAdmin = 0,
    kUser = 1,
    kVip = 2
  };

  class Observer {//NOLINT
   public:
    virtual ~Observer() = default;
    virtual void OnSessionCountChanged(const EndUserPtr &account) = 0;
  };

  using ObserverPtr = std::shared_ptr<Observer>;
  using ObserverWeakPtr = std::weak_ptr<Observer>;

  explicit User(uint32_t id,
    Role role,
    std::string email,std::string password,
    std::string nickname,
    std::string secret_id,std::string secret_key,
    uint32_t coin,
    uint16_t session_limit,
    uint32_t vip_expired_at);
  void ChangePassword(const std::string &password);
  bool VerifyPassword(const std::string &password);
  bool VerifySecret(const std::string &secret_id,const std::string &secret_key);
  void ClearSessionCount();

  [[nodiscard]] const std::string &get_password_hash();

  [[nodiscard]] uint32_t get_coin() const {
    return coin_;
  }

  const std::string &get_secret_key() {
    return secret_key_;
  }

  [[nodiscard]] uint32_t get_id() const{
    return id_;
  }

  [[nodiscard]] Role get_role() const{
    return role_.load(std::memory_order_relaxed);
  }

  [[nodiscard]] const std::string &get_email() const{
    return email_;
  }

  [[nodiscard]] const std::string &get_nickname() const {
    return nickname_;
  }

  [[nodiscard]] const std::string &get_secret_id() const{
    return secret_id_;
  }
 private:
  [[nodiscard]] bool IsVip(uint32_t now_time = GetNowTime()) const {
    return role_.load(std::memory_order_relaxed) == Role::kVip && vip_expired_at_.load(std::memory_order_relaxed) > now_time;
  }
 public:
  [[nodiscard]] uint16_t get_session_limit(uint32_t now_time = GetNowTime()) const {
    return IsVip(now_time) ? base_session_limit_.load(std::memory_order_relaxed) + 500 : base_session_limit_.load(std::memory_order_relaxed);
  }

  [[nodiscard]] uint32_t get_vip_expired_at() const {
    return vip_expired_at_.load(std::memory_order_relaxed);
  }

  [[nodiscard]] uint16_t get_today_session_count() const {
    return today_session_count_.load(std::memory_order_relaxed);
  }

  [[nodiscard]] uint16_t get_now_session_count();

  ResultCode EndUserLogin(const EndUserPtr &end_user,const std::string &session_token,
    uint32_t project_id,const std::string &machine_id,const std::string &password);
  ResultCode EndUserTick(uint32_t end_user_id,const std::string &session_token,
    const std::string &machine_id);
  ResultCode EndUserLogout(uint32_t end_user_id,const std::string &session_token,
    const std::string &machine_id);
  EndUserPtr FindEndUser(uint32_t end_user_id);
  EndUserPtr FindEndUser(uint32_t project_id,const std::string &username);
  void TryCacheEndUser(EndUserPtr &end_user);
  void RemoveEndUser(uint32_t end_user_id);
  void RemoveEndUser(uint32_t project_id,const std::string &username);
  void AddObserver(const ObserverPtr &observer);
  void RemoveObserver(const ObserverPtr &observer);
  bool HasObserver();
  bool HasEndUser();
  Json::Value GetDeviceCountWithEndUser();
  
  CloudFunctionPtr LockCloudFunction(uint32_t cloud_computing_id);
  void UnlockCloudFunction(const CloudFunctionPtr &cloud_function);
  void AddCloudFunction(CloudFunctionPtr cloud_function);
  void CloudFunctionChanged(uint32_t cloud_computing_id);
 private:
  void RawRemoveEndUser(uint32_t end_user_id);
  EndUserPtr RawFindEndUser(uint32_t end_user_id);

  void NotifySessionCountChanged(const EndUserPtr &end_user);
  void TryRemoveEndUserOnCache(uint32_t end_user_id);


  uint32_t id_;
  std::atomic<Role> role_;
  std::string nickname_;
  std::string email_;
  std::string password_hash_;
  std::string secret_id_;
  std::string secret_key_;
  std::atomic_uint32_t vip_expired_at_;
  std::atomic_uint32_t coin_;
  std::atomic_uint16_t base_session_limit_;
  std::atomic_uint16_t today_session_count_;
  std::shared_mutex mutex_;

  std::shared_mutex end_user_mutex_;
  std::unordered_map<uint32_t,EndUserPtr> end_users_;
  std::unordered_map<EndUsesrIndex,uint32_t,EndUserIndexHash> end_user_username2id_;



  std::vector<ObserverWeakPtr> observers_;
  std::shared_mutex observer_mutex_;

  std::shared_mutex cloud_function_mutex_;
  std::vector<CloudFunctionInfo> cloud_functions_;
};

using UserPtr = std::shared_ptr<User>;