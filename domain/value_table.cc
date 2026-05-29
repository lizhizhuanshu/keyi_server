#include "value_table.h"

bool ValueTable::GetValue(const std::string_view &key,Value &value) const{
  auto it = table_.find(key.data());
  if(it == table_.cend()){
    return false;
  }
  value = it->second;
  return true;
} 


ValueTable::ResultCode ValueTable::SetValue(const std::string_view &key,const std::string_view &value){
  if(memory_size_ + key.size() + value.size() > kMaxMemorySize){
    return kMemoryOverflow;
  }
  memory_size_ += sizeof(std::string) + key.size() + value.size();
  table_[key.data()] = std::string(value);
  return kSuccess;
}

ValueTable::ResultCode ValueTable::SetValue(const std::string_view &key,int64_t value){
  if(memory_size_ + sizeof(int64_t) + key.size() > kMaxMemorySize){
    return kMemoryOverflow;
  }
  memory_size_ += sizeof(int64_t) + key.size();
  table_[key.data()] = value;
  return kSuccess;
}

ValueTable::ResultCode ValueTable::SetValue(const std::string_view &key,double value){
  if(memory_size_ + sizeof(double) + key.size() > kMaxMemorySize){
    return kMemoryOverflow;
  }
  memory_size_ += sizeof(double) + key.size();
  table_[key.data()] = value;
  return kSuccess;
}

ValueTable::ResultCode ValueTable::SetValue(const std::string_view &key,bool value){
  if(memory_size_ + sizeof(bool) + key.size() > kMaxMemorySize){
    return kMemoryOverflow;
  }
  memory_size_ += sizeof(bool) + key.size();
  table_[key.data()] = value;
  return kSuccess;
}

bool ValueTable::DeleteValue(const std::string_view &key){
  auto it = table_.find(key.data());
  if(it == table_.cend()){
    return false;
  }
  uint32_t value_size = 0;
  switch(it->second.index()){
    case 0:
      value_size = sizeof(bool);
      break;
    case 1:
      value_size = sizeof(int64_t);
      break;
    case 2:
      value_size = sizeof(double);
      break;
    case 3:
      auto &str = std::get<std::string>(it->second);
      value_size = str.size();
      break;
  }
  memory_size_ -= (value_size + it->first.size());
  table_.erase(it);
  return true;
}
