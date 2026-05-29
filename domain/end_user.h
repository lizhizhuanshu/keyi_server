#pragma once

#include "charge_type.h"
#include <atomic>
#include <cassert>
#include <cstdint>
#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <utility>

class EndUser {
 public:
  enum class Result: int {
    kProjectIdMismatch = 1,
    kSessionLimit = 2,
    kSuspended = 3,
    kAmountNotEnough = 5,
    kSuccess = 6,
    kTopLogin = 7,
    kPasswordError = 9
  };

  EndUser(uint32_t id,uint32_t owner, uint32_t project_id,
    std::string  username,bool active):
    id_(id), owner_(owner), project_id_(project_id), username_(std::move(username)),
    active_(active) {}
  static std::string PasswordHash(const std::string& password);
  EndUser(EndUser&&) = delete;
  EndUser& operator=(EndUser&&) = delete; 
  EndUser(const EndUser&) = delete;
  EndUser& operator=(const EndUser&) = delete;
  virtual ~EndUser() = default;
  Result Lock(const std::string& session_token,uint32_t project_id,
    const std::string& machine_id,const std::string& password);
  Result Tick(const std::string& session_token,const std::string& machine_id);
  bool Unlock(const std::string& session_token,const std::string& machine_id);
  [[nodiscard]] uint32_t get_id() const {
    return id_;
  }

  [[nodiscard]] uint32_t get_owner() const {
    return owner_;
  }
  
  [[nodiscard]] uint32_t get_project_id() const {
    return project_id_;
  }
  [[nodiscard]] const std::string& get_username() const {
    return username_;
  }

  [[nodiscard]] bool is_active() const {
    return active_.load(std::memory_order_relaxed);
  }
  void set_active(bool active) {
    active_.store(active, std::memory_order_relaxed);
  }

  virtual uint16_t get_session_limit() = 0;
  virtual uint16_t get_session_count() = 0;
  virtual uint32_t get_amount_or_time() = 0;
  virtual ChargeType get_charge_type() = 0;
  virtual uint16_t ClearSessionCount() = 0;
  virtual bool VerifyPassword(const std::string& password) = 0;
  virtual void Recharge(uint32_t amount_or_time) = 0;
 protected:
  virtual Result OnLock(const std::string &session_token,const std::string &machine_id,const std::string& password) = 0;
  virtual Result OnTick(const std::string &session_token,const std::string &machine_id) = 0;
  virtual bool OnUnlock(const std::string &session_token,const std::string &machine_id) = 0;
 private:
  uint32_t id_;
  uint32_t owner_;
  uint32_t project_id_;
  std::string username_;
  std::atomic_bool active_;
};

using EndUserPtr = std::shared_ptr<EndUser>;

class WithPassword {
 public:
  bool VerifyPassword(const std::string& password);
 private:
  std::string password_;
 public:
  void SetPassword(const std::string& password) {
    password_ = password;
  }
};

class NoPassword {
 public:
  bool VerifyPassword(const std::string& /*password*/) {
    return true;
  }
};

class WithOneSessionLimit {
 public:
  explicit WithOneSessionLimit(uint16_t /*session_limit*/):session_locked_(false){}
  bool LoginSession(const std::string& session_token,const std::string& machine_id);
  bool CheckSession(const std::string& session_token,const std::string& machine_id);
  bool OverwriteSession(const std::string& session_token,const std::string& machine_id);
  uint16_t GetSessionLimit() {
    return 1;
  }
  uint16_t GetSessionCount() {
    return session_locked_.load(std::memory_order_relaxed) ? 1 : 0;
  }

  uint16_t ClearSessionCount() {
    return session_locked_.exchange(false, std::memory_order_relaxed) ? 1 : 0;
  }
 private:
  std::atomic_bool session_locked_;
  std::string session_token_;
  std::string machine_id_;
  std::shared_mutex mutex_;
};

class WithMultiSessionLimit {
 public:
  explicit WithMultiSessionLimit(uint16_t session_limit):session_limit_(session_limit), session_count_(0) {}
  bool LoginSession(const std::string& session_token,const std::string& machine_id);
    bool CheckSession(const std::string& session_token,const std::string& machine_id);
  bool OverwriteSession(const std::string& session_token,const std::string& machine_id);
  uint16_t GetSessionCount() {
    return session_count_.load(std::memory_order_relaxed);
  }
  uint16_t GetSessionLimit() const {
    return session_limit_;
  }  
  uint16_t ClearSessionCount() {
    return session_count_.exchange(0, std::memory_order_relaxed);
  }
 private:
  bool TryAddSessionCount();
  bool TrySubSessionCount();

  uint16_t session_limit_;
  std::atomic_uint16_t session_count_;
  std::unordered_map<std::string,std::string> session_tokens_;
  std::shared_mutex mutex_;
};

class WithAmount {
 public:
  explicit WithAmount(uint32_t amount):amount_(amount) {}
  bool FirstLogin();
  bool OnTick() {
    return true;
  }
  uint32_t GetAmountOrTime() {
    return amount_.load(std::memory_order_relaxed);
  }
  ChargeType GetChargeType() {
    return ChargeType::kCount;
  }
  void Recharge(uint32_t amount_or_time){
    amount_.fetch_add(amount_or_time,std::memory_order_relaxed);
  }
 private:
  std::atomic_uint32_t amount_;
};  

class WithTime {
 public:
  explicit WithTime(uint32_t expired_time):expired_time_(expired_time) {}
  bool FirstLogin() {
    return NotExpired();
  }
  bool OnTick() {
    return NotExpired();
  }
  uint32_t GetAmountOrTime() {
    return expired_time_.load(std::memory_order_relaxed);
  }
  ChargeType GetChargeType() {
    return ChargeType::kTime;
  }
  void Recharge(uint32_t amount_or_time){
    expired_time_.fetch_add(amount_or_time,std::memory_order_relaxed);
  }
 private:
  bool NotExpired();
  std::atomic_uint32_t expired_time_;
};  


template<typename Password,typename SessionLimit,typename Charge>
class EndUserTemplate : public EndUser, public Password, public SessionLimit, public Charge {
 public:
  EndUserTemplate(uint32_t id, uint32_t owner, uint32_t project_id,
    std::string  username,bool active,uint16_t session_limit,uint32_t amount_or_time):
    EndUser(id, owner, project_id, std::move(username), active),
    Password(), SessionLimit(session_limit), Charge(amount_or_time) {}
  using Password::VerifyPassword;
  using SessionLimit::LoginSession;
  using SessionLimit::CheckSession;
  using SessionLimit::OverwriteSession;
  using Charge::FirstLogin;
  using Charge::OnTick;

  uint16_t get_session_limit() override {
    return SessionLimit::GetSessionLimit();
  }
  uint16_t get_session_count() override {
    return SessionLimit::GetSessionCount();
  }
  uint32_t get_amount_or_time() override {
    return Charge::GetAmountOrTime();
  }
  ChargeType get_charge_type() override {
    return Charge::GetChargeType();
  }
  uint16_t ClearSessionCount() override {
    return SessionLimit::ClearSessionCount();
  }
  bool VerifyPassword(const std::string& password) override {
    return Password::VerifyPassword(password);
  }
  void Recharge(uint32_t amount_or_time) override {
    Charge::Recharge(amount_or_time);
  }
 protected:
  Result OnLock(const std::string &session_token,const std::string &machine_id,const std::string& password) override;
  Result OnTick(const std::string &session_token,const std::string &machine_id) override;
  bool OnUnlock(const std::string &session_token,const std::string &machine_id) override;
};

template<typename Password,typename SessionLimit,typename Charge>
EndUser::Result EndUserTemplate<Password,SessionLimit,Charge>::OnLock(const std::string &session_token,const std::string &machine_id,const std::string& password) {
  if (!VerifyPassword(password)) {
    return Result::kPasswordError;
  }
  if (!FirstLogin()){
    return Result::kAmountNotEnough;
  }
  if (!LoginSession(session_token,machine_id)) {
    return Result::kSessionLimit;
  }
  return Result::kSuccess;
}

template<typename Password,typename SessionLimit,typename Charge>
EndUser::Result EndUserTemplate<Password,SessionLimit,Charge>::OnTick(const std::string &session_token,const std::string &machine_id) {
  if (!OnTick()) {
    return Result::kAmountNotEnough;
  }
  if (!CheckSession(session_token,machine_id)) {
    return Result::kSessionLimit;
  }
  return Result::kSuccess;
}

template<typename Password,typename SessionLimit,typename Charge>
bool EndUserTemplate<Password,SessionLimit,Charge>::OnUnlock(const std::string &session_token,const std::string &machine_id) {
  return OverwriteSession(session_token,machine_id);
}


using OneSessionEndUser = EndUserTemplate<NoPassword,WithOneSessionLimit,WithAmount>;
using MultiSessionEndUser = EndUserTemplate<NoPassword,WithMultiSessionLimit,WithAmount>;
using OneSessionTimeEndUser = EndUserTemplate<NoPassword,WithOneSessionLimit,WithTime>;
using MultiSessionTimeEndUser = EndUserTemplate<NoPassword,WithMultiSessionLimit,WithTime>;

using PasswordOneSessionEndUser = EndUserTemplate<WithPassword,WithOneSessionLimit,WithAmount>;
using PasswordMultiSessionEndUser = EndUserTemplate<WithPassword,WithMultiSessionLimit,WithAmount>;
using PasswordOneSessionTimeEndUser = EndUserTemplate<WithPassword,WithOneSessionLimit,WithTime>;
using PasswordMultiSessionTimeEndUser = EndUserTemplate<WithPassword,WithMultiSessionLimit,WithTime>;

