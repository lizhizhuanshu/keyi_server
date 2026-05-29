import requests
import time
import os
from enum import Enum, IntEnum
import utils

# 账号当前的计费类型，1为次数计费，2为时间计费

server_host = os.getenv('TEST_SERVER_HOST')
class Session:
  host:str = f"{server_host}/v1"
  sessionToken:str = None
  verifyKey:str = None
  errorCode:int = 0
  notice:str = ""
  data:str = ""
  balance:int = 0 # 账号当前的余额，时间计费时为剩余时间，单位为秒，次数计费时为剩余次数
  chargeType:utils.ChargeType = utils.ChargeType.COUNT
  def __init__(self,secretId:str,secretKey:str,projectId:int):
    self.secretId = secretId
    self.secretKey = secretKey
    self.projectId = projectId 
  
  def login(self,username:str,machineId:str,password:str=None,time_shift:int=0):
    nowTime = int(time.time())+time_shift
    response = requests.post(f"{self.host}/login",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "projectId":self.projectId,
      "username":username,
      "password":password,
      "machineId":machineId,
      "timestamp":nowTime
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    code = data["code"]
    if code != 0:
      self.errorCode = code
      return False
    self.sessionToken = data["sessionToken"]
    self.verifyKey = data["nextKey"]
    self.balance = data["balance"]
    self.chargeType = utils.ChargeType(data["chargeType"])
    self.notice = data["notice"]
    self.data = data["data"]
    return True
  
  def tick(self):
    response = requests.post(f"{self.host}/tick",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "key":self.verifyKey
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    
    data = response.json()
    code = data["code"]
    if code == 0:
      self.verifyKey = data["nextKey"]
      return True
    
    self.errorCode = code
    return False

  def logout(self):
    response = requests.post(f"{self.host}/logout",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "key":self.verifyKey
    })
    if response.status_code  != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    code = data["code"]
    if code == 0:
      self.sessionToken = None
      self.verifyKey = None
      return True
    self.errorCode = code
    return False
  
  def setValue(self,**kwargs):
    response = requests.post(f"{self.host}/set_value",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "data":kwargs
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  
  def getValue(self,*args):
    response = requests.post(f"{self.host}/get_value",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "keys":args
    })
    data = response.json()
    if data["code"] == 0:
      return data["values"]
    self.errorCode = data["code"]
    return None
  
  def call(self,method,*args):
    response = requests.post(f"{self.host}/call",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "method":method,
      "args":args
    })
    data = response.json()
    if data["code"] == 0:
      return data["data"]
    self.errorCode = data["code"]    
    return None
  
  def setConfig(self,data:str):
    response = requests.post(f"{self.host}/set_config",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken,
      "data":data
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  
  def getConfig(self):
    response = requests.post(f"{self.host}/get_config",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "sessionToken":self.sessionToken
    })
    data = response.json()
    if data["code"] == 0:
      return data["data"]
    self.errorCode = data["code"]
    return None
  
  def _send_code(self,email:str,type:int):
    response = requests.post(f"{self.host}/send_verify_code",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "email":email,
      "projectId":self.projectId,
      "type":type
    })
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False

  def send_register_code(self,email:str):
    return self._send_code(email,1)
  
  def send_reset_password_code(self,email:str):
    return self._send_code(email,2)
  
  def register_account(self,email:str,password:str,nickname:str,verifyCode:int):
    response = requests.post(f"{self.host}/register_account",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "email":email,
      "password":password,
      "projectId":self.projectId,
      "nickname":nickname,
      "verifyCode":verifyCode
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  
  def reset_password(self,email:str,password:str,verifyCode:int):
    response = requests.post(f"{self.host}/reset_password",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "projectId":self.projectId,
      "email":email,
      "password":password,
      "verifyCode":verifyCode
    })
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  
  def change_password(self,email:str,password:str,newPassword:str):
    response = requests.post(f"{self.host}/change_password",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "email":email,
      "password":password,
      "newPassword":newPassword,
      "projectId":self.projectId
    })
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  
  def recharge(self,account:str,keyCode:str,forceReplace:bool=False):
    response = requests.post(f"{self.host}/recharge",json={
      "secretId":self.secretId,
      "secretKey":self.secretKey,
      "projectId":self.projectId,
      "account":account,
      "keyCode":keyCode,
      "forceReplace":forceReplace
    })
    if response.status_code != 200:
      self.errorCode = response.status_code
      return False
    data = response.json()
    if data["code"] == 0:
      return True
    self.errorCode = data["code"]
    return False
  





class ErrorCode(IntEnum):
  kSuccess = 0
  kTooManyRequests = 429
  kUnknownError = 1000
  kInvalidSecretIdOrKey = 1001
  kInvalidAccountOrPassword = 1002
  kAccountSuspended = 1003
  kInvalidProject = 1004
  kInvalidTimestamp = 1005
  kInvalidMachineId = 1006
  kInvalidSessionTokenOrKey = 1007
  kTooManyDevice = 1008
  kSessionLimit = 1009
  kAccountBalanceNotEnough = 1010
  # Cloud related error codes
  kInvalidCloudFunction = 1100
  kCallException = 1101
  kExtraDataTooLong = 1102

  # Account related error codes
  kAccountAlreadyExist = 1200
  kInvalidVerifyCode = 1201
  kInvalidVerifyCodeType = 1202
  kChargeTypeOrSessionLimitNotMatch = 1203
  kKeyCardNotExistOrUsed = 1204

