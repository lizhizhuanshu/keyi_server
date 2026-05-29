
import time
from session import Session
import utils
import keyi.keyi_kami as keyi_kami
from conftest import get_project_id,get_secret_info
import pytest
from dotenv import load_dotenv
from typing import TypedDict
import os

load_dotenv()

def test_simple(user_session:Session):
  response = utils.new_mould(user_session,"mould","remark",utils.MouldType.kMinute,100,1)
  utils.common_error_check(response)
  mould_id = response.json()["id"]
  response = utils.new_project(user_session,"project","notice","data",None,mould_id)
  utils.common_error_check(response)
  project_id = response.json()["id"]
  secret_id,secret_key = get_secret_info(user_session)
  kami = keyi_kami.Session(secret_id,secret_key,project_id)
  email = os.getenv("TEST_EMAIL")
  email_password = os.getenv("TEST_EMAIL_PASSWORD")
  email_host = os.getenv('TEST_IMAP_SERVER')
  assert kami.send_register_code(email)
  code = utils.get_code_from_email(email,email_password,email_host,int(time.time()))
  assert kami.register_account(email,email_password,"test",code)
  assert kami.login(email,"machine_id",email_password)
  assert kami.tick()
  assert kami.logout()
  new_password = "123456"
  assert kami.change_password(email,email_password,new_password)
  assert kami.login(email,"machine_id",new_password)
  assert kami.logout()
  assert kami.send_reset_password_code(email)
  code = utils.get_code_from_email(email,email_password,email_host,int(time.time()))
  assert kami.reset_password(email,email_password,code)
  assert kami.login(email,"machine_id",email_password)
  assert kami.logout()
  utils.delete_project(user_session,project_id)
  utils.delete_mould(user_session,mould_id)
  
def test_recharge(user_session:Session):
  response = utils.new_project(user_session,"project","notice","data")
  utils.common_error_check(response)
  project_id = response.json()["id"]
  secret_id,secret_key = get_secret_info(user_session)
  kami = keyi_kami.Session(secret_id,secret_key,project_id)
  email = os.getenv("TEST_EMAIL")
  email_password = os.getenv("TEST_EMAIL_PASSWORD")
  email_host = os.getenv('TEST_IMAP_SERVER')
  assert kami.send_register_code(email)
  code = utils.get_code_from_email(email,email_password,email_host,int(time.time()))
  assert kami.register_account(email,email_password,"test",code)
  assert kami.login(email,"machine_id",email_password) == False
  assert kami.errorCode == keyi_kami.ErrorCode.kAccountBalanceNotEnough
  response = utils.new_keycard(user_session,"keycard",project_id,1,1,1,utils.ChargeType.COUNT)
  utils.common_error_check(response)
  keycard = response.json()["data"][0]
  keycard_code = keycard["code"]
  assert kami.recharge(email,keycard_code)
  assert kami.login(email,"machine_id",email_password)
  assert kami.balance == 0
  assert kami.chargeType == utils.ChargeType.COUNT
  assert kami.logout()
  assert kami.login(email,"machine_id",email_password) == False
  assert kami.errorCode == keyi_kami.ErrorCode.kAccountBalanceNotEnough
  response = utils.new_keycard(user_session,"keycard",project_id,1,1,30,utils.ChargeType.TIME)
  utils.common_error_check(response)
  keycard = response.json()["data"][0]
  keycard_code = keycard["code"]
  assert kami.recharge(email,keycard_code)
  assert kami.login(email,"machine_id",email_password)
  assert abs(kami.balance - 30) <= 2
  assert kami.chargeType == utils.ChargeType.TIME
  assert kami.logout()
  response = utils.new_keycard(user_session,"keycard",project_id,2,1,30,utils.ChargeType.TIME)
  utils.common_error_check(response)
  keycard = response.json()["data"][0]
  keycard_code = keycard["code"]
  assert kami.recharge(email,keycard_code) == False
  assert kami.errorCode == keyi_kami.ErrorCode.kChargeTypeOrSessionLimitNotMatch

  response = utils.new_keycard(user_session,"keycard",project_id,1,1,30,utils.ChargeType.TIME)
  utils.common_error_check(response)
  keycard = response.json()["data"][0]
  keycard_code = keycard["code"]
  assert kami.login(keycard_code,"machine_id") == True
  assert (kami.balance - 30) <= 2
  assert kami.chargeType == utils.ChargeType.TIME
  assert kami.logout()

  assert kami.recharge(email,keycard_code) == False
  assert kami.errorCode == keyi_kami.ErrorCode.kKeyCardNotExistOrUsed
  utils.delete_project(user_session,project_id)

  



