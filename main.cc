#include "cloud_computing_check_imp.h"
#include "end_user_repository_imp.h"
#include "adaptive_blacklisting_service.h"
#include "application_firewail.h"
#include "common_cloud_computing_repository.h"
#include "common_cloud_function_factory.h"
#include "keyi_config.h"
#include "net_authorization_service.h"
#include "project_repository.h"
#include "service_manager.h"
#include "user_cached_repository.h"
#include "user_repository.h"
#include "utils.h"
#include "verify_code_service.h"
#include "web_session_service.h"
#include <drogon/drogon.h>
#include <memory>

static void StartServices(){
  auto user_repository = std::make_unique<UserCachedRepository>();
  user_repository->StartAutoCleanCacheTask(kUserCacheCleanInterval,kUserCacheExpireTime);
  auto end_user_repository = std::make_unique<EndUserRepositoryImp>();
  ServiceManager::GetInstance().Register<UserRepository>(std::move(user_repository));
  ServiceManager::GetInstance().Register<EndUserRepository>(std::move(end_user_repository));
  ServiceManager::GetInstance().Register(std::make_unique<ProjectRepository>());
  ServiceManager::GetInstance().Register<CloudFunctionFactory>(std::make_unique<CommonCloudFunctionFactory>());
  ServiceManager::GetInstance().Register<CloudComputingRepository>(std::make_unique<CommonCloudComputingRepository>());
  ServiceManager::GetInstance().Register<CloudComputingCheck>(std::make_unique<CloudComputingCheckImp>());
  auto net_authorization_service = std::make_unique<NetAuthorizationService>(
    ServiceManager::GetInstance().GetService<UserRepository>(),
    ServiceManager::GetInstance().GetService<EndUserRepository>(),
    ServiceManager::GetInstance().GetService<ProjectRepository>(),
    ServiceManager::GetInstance().GetService<CloudComputingRepository>(),
    ServiceManager::GetInstance().GetService<CloudFunctionFactory>()
  );
  net_authorization_service->StartAutoCleanSessionTask(kSessionCleanInterval,kSessionExpiredTime);
  net_authorization_service->StartAutoUpdateOnlineTimeTask();
  ServiceManager::GetInstance().Register(std::move(net_authorization_service));

  auto web_session_service = std::make_unique<WebSessionService>();
  web_session_service->StartAutoCleanSessionTask(kSessionCleanInterval,kSessionExpiredTime);
  ServiceManager::GetInstance().Register(std::move(web_session_service));

  auto verify_code_service = std::make_unique<VerifyCodeService>();
  verify_code_service->StartAutoCleanVerifyCodeTask(kVerifyCodeCleanInterval,kVerifyCodeExpireTime);
  ServiceManager::GetInstance().Register(std::move(verify_code_service));

  auto application_firewall = std::make_unique<ApplicationFirewall>();
  application_firewall->AddToWhiteList("127.0.0.1");
  application_firewall->StartAutoCleanExpiredIpTask(kApplicationFirewallCleanInterval);
  ServiceManager::GetInstance().Register(std::move(application_firewall));

  auto adaptive_blacklisting_service = std::make_unique<AdaptiveBlacklistingService>(
    ServiceManager::GetInstance().GetService<ApplicationFirewall>(),
    kAdaptiveBlacklistingTimeWindow,
    kAdaptiveBlacklistingBlackListTime
  );
  adaptive_blacklisting_service->StartAutoCleanExpiredIpTask(kAdaptiveBlacklistingCleanInterval,kAdaptiveBlacklistingExpiredTime  );
  ServiceManager::GetInstance().Register(std::move(adaptive_blacklisting_service));

}

int main(int argc,char* argv[]) {
  std::string config_file = "../config.yaml";
  if(argc == 2){
    config_file = argv[1];
  }
  LOG_INFO << "config file: " << config_file;
  drogon::app().loadConfigFile(config_file);
  SyncTime();
  StartServices();
  drogon::app().getLoop()->runEvery(1,SyncTime);
  drogon::app().run();
  return 0;
}
