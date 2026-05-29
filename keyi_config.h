#pragma once

constexpr int kAccessTokenLength = 24;
constexpr int kRefreshTokenLength = 24;
constexpr int kSessionTokenLength = 16;
constexpr int kSessionKeyLength = 12;

constexpr int kOneMinuteSeconds = 60;
constexpr int kOneHourSeconds = 3600;
constexpr int kOneDaySeconds = kOneHourSeconds * 24;
constexpr int kOneWeekSeconds = kOneDaySeconds * 7;
constexpr int kOneMonthSeconds = kOneDaySeconds * 30;
constexpr int kOneYearSeconds = kOneDaySeconds * 365;


constexpr int kUserCacheCleanInterval = 60;
constexpr int kUserCacheExpireTime = 60;
constexpr int kKeyCardCacheExpiredTime = 60 *5;
constexpr int kKeyCardCacheCleanInterval = 60 * 5;
constexpr int kTickTimeoutTime = 60;
constexpr int kSessionExpiredTime = 60*10;
constexpr int kSessionCleanInterval = 60*5;
constexpr int kSessionCountTimeWindow = 60;


constexpr int kVerifyCodeExpireTime = 60*5;
constexpr int kVerifyCodeCleanInterval = 60*5;

constexpr int kApplicationFirewallCleanInterval = kOneHourSeconds;

constexpr int kAdaptiveBlacklistingTimeWindow = 60;
constexpr int kAdaptiveBlacklistingBlackListTime = kOneWeekSeconds;
constexpr int kAdaptiveBlacklistingCleanInterval = kOneHourSeconds;
constexpr int kAdaptiveBlacklistingExpiredTime = kOneMinuteSeconds * 10;

constexpr int kVipPrice = 180;
constexpr int kOneYearVipPrice = 2000;
constexpr int kVipSessionLimit = 500;
constexpr int kRefuelingSessionLimit = 100;
constexpr int kVipRefuelingPrice = 50;
constexpr int kRefuelingPrice = 80;

constexpr int kExtraDataMaxLength = 4096;