#include <any>
#include <memory>
#include <typeinfo>
#include <unordered_map>

class ServiceManager {
 public:
 
  static ServiceManager& GetInstance() {
    static ServiceManager instance;
    return instance;
  }

  template<typename T>
  T* GetService();
  template<typename T>
  void Register(std::unique_ptr<T> service);
 private:
  std::unordered_map<std::string,std::any> services_;
};

template<typename T>
T* ServiceManager::GetService() {
  auto it = services_.find(typeid(T).name());
  if (it == services_.end()) {
    return nullptr;
  }
  return std::any_cast<T*>(it->second);
}

template<typename T>
void ServiceManager::Register(std::unique_ptr<T> service) {
  services_[typeid(T).name()] = service.release();
}
