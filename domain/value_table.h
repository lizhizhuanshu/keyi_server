#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <variant>

class ValueTable{
 public:
  enum class ValueType:int{
    kNull = 0,
    kBoolean = 1,
    kInt = 2,
    kDouble = 3,
    kString = 4,
  };
  using Value = std::variant<std::monostate,bool,int64_t,double,std::string>;
  enum ResultCode{
    kSuccess = 0,
    kMemoryOverflow = 1,
  };
  bool GetValue(const std::string_view &key,Value &value) const;
  ResultCode SetValue(const std::string_view &key,const std::string_view &value);
  ResultCode SetValue(const std::string_view &key,int64_t value);
  ResultCode SetValue(const std::string_view &key,double value);
  ResultCode SetValue(const std::string_view &key,bool value);  
  bool DeleteValue(const std::string_view &key);
 private:
  static constexpr uint32_t kMaxMemorySize = 1024 * 1024;
  std::unordered_map<std::string,Value> table_;
  uint32_t memory_size_;
};