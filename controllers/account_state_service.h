#pragma once

#include "user_repository.h"
#include "web_session_service.h"
#include <drogon/WebSocketController.h>


class AccountStateService : public drogon::WebSocketController<AccountStateService>
{
 public:
  AccountStateService();
  void handleNewMessage(const drogon::WebSocketConnectionPtr& conn,
                                std::string && message,
                                const drogon::WebSocketMessageType & type) override;
  void handleNewConnection(const drogon::HttpRequestPtr & req,
                                    const drogon::WebSocketConnectionPtr& conn) override;
  void handleConnectionClosed(const drogon::WebSocketConnectionPtr& conn) override;
  WS_PATH_LIST_BEGIN
  WS_PATH_ADD("/account_state","WafMiddleware");
  WS_PATH_LIST_END

 private:
  WebSessionService * web_session_service_;
  UserRepository * user_repository_;
};
