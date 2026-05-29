#include "account_state_service.h"
#include "service_manager.h"
#include "user.h"
#include <json/value.h>

class Session:public User::Observer {
 public:
  Session(UserPtr user,drogon::WebSocketConnectionPtr conn)
    :user_(std::move(user)),conn_(std::move(conn))
  {
  }
  UserPtr& user() {
    return user_;
  }
  void OnSessionCountChanged(const EndUserPtr &account) override;
 private:
  UserPtr user_;
  drogon::WebSocketConnectionPtr conn_;
};

AccountStateService::AccountStateService() : 
  user_repository_(ServiceManager::GetInstance().GetService<UserRepository>()),
  web_session_service_(ServiceManager::GetInstance().GetService<WebSessionService>())
{
}

void AccountStateService::handleNewMessage(const drogon::WebSocketConnectionPtr& conn,
 std::string &&message, const drogon::WebSocketMessageType &type)
{
  auto session = conn->getContext<Session>();
  if (!session) return;
  if (type == drogon::WebSocketMessageType::Text) {
    Json::Value value(Json::objectValue);
    if(message == "device_count_with_account"){
      value["type"] = 2;
      value["data"] = session->user()->GetDeviceCountWithEndUser();
    }
    conn->sendJson(value);
  }
}

void AccountStateService::handleNewConnection(const drogon::HttpRequestPtr &req, const drogon::WebSocketConnectionPtr& conn)
{
  auto token = req->getParameter("token");
  LOG_TRACE << "account_state_service token: " << token;
  uint32_t user_id = web_session_service_->FindUserIdByAccessToken(token);
  if(user_id == 0){
    conn->forceClose();
    return;
  }
  user_repository_->AsyncFindById(user_id,[conn = conn](UserPtr user){
    if(user){
      auto session = std::make_shared<Session>(user,conn);
      conn->setContext(session);
      user->AddObserver(session);
    }
  });
}

void AccountStateService::handleConnectionClosed(const drogon::WebSocketConnectionPtr& conn)
{
  auto session = conn->getContext<Session>();
  if (session) {
    session->user()->RemoveObserver(session);
    conn->clearContext();
  }
}

void Session::OnSessionCountChanged(const EndUserPtr &account) {
  Json::Value value(Json::objectValue);
  value["type"] = 1;
  value["count"] = account->get_session_count();
  value["id"] = account->get_id();
  if (account->get_charge_type() == ChargeType::kCount) {
    value["amount"] = account->get_amount_or_time();
  }
  conn_->sendJson(value);
}




