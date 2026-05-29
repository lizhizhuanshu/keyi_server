
#pragma once

enum class ResultCode:int {
  kSuccess = 0,
  kTooManyRequests = 429,
  kUnknownError = 1000,
  kInvalidSecretIdOrKey = 1001,
  kInvalidAccountOrPassword = 1002,
  kAccountSuspended = 1003,
  kInvalidProject = 1004,
  kInvalidTimestamp = 1005,
  kInvalidMachineId = 1006, 
  kInvalidSessionTokenOrKey = 1007,
  kTooManyDevice = 1008,
  kSessionLimit = 1009,
  kAccountBalanceNotEnough = 1010,

  //cloud 相关的错误码
  kInvalidCloudFunction = 1100,
  kCallException = 1101,
  kExtraDataTooLong = 1102,


  //account 相关的错误码
  kAccountAlreadyExist = 1200,
  kInvalidVerifyCode = 1201,
  kInvalidVerifyCodeType = 1202,
  kChargeTypeOrSessionLimitNotMatch = 1203,
  kKeyCardNotExistOrUsed = 1204,
};
