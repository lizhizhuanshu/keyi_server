/**
 *
 *  LoginFilter.h
 *
 */

#pragma once

#include "web_session_service.h"
#include <drogon/HttpFilter.h>


class LoginFilter : public drogon::HttpFilter<LoginFilter>
{
 public:
  LoginFilter();
  void doFilter(const drogon::HttpRequestPtr &req,
                drogon::FilterCallback &&fcb,
                drogon::FilterChainCallback &&fccb) override;
 private:
  WebSessionService* web_session_service_;
};

