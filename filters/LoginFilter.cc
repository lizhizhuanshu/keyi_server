/**
 *
 *  LoginFilter.cc
 *
 */

#include "LoginFilter.h"
#include "service_manager.h"
#include "utils.h"

#include <trantor/utils/Logger.h>


using namespace drogon;//NOLINT

void LoginFilter::doFilter(const HttpRequestPtr &req,
                         FilterCallback &&fcb,
                         FilterChainCallback &&fccb)
{
    //Get the Authorization header
    auto auth = req->getHeader("Authorization");
    //Check if the token is valid
    if (!EarseBearer(auth) || IsInvalidAccessToken(auth))
    {
        //Invalid token
        auto res = drogon::HttpResponse::newHttpResponse();
        res->setStatusCode(k401Unauthorized);
        fcb(res);
        return;
    }
    //Check if the token is valid
    auto user_id = web_session_service_->FindUserIdByAccessToken(auth);
    if (user_id == 0)
    {
        auto res = drogon::HttpResponse::newHttpResponse();
        res->setStatusCode(k401Unauthorized);
        fcb(res);
        return;
    }
    req->attributes()->insert("userId", user_id);
    fccb();
}

LoginFilter::LoginFilter() : web_session_service_(ServiceManager::GetInstance().GetService<WebSessionService>()) {
}
