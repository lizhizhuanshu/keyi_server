
import pytest
from session import Session
import utils
import keyi.keyi_kami as keyi_kami
import time
from conftest import get_project_id, get_secret_info

from typing import TypedDict

class Context(TypedDict):
  keycard_id:int
  key_code:str
  machine_id:str
  project_id:int
  secret_id:str
  secret_key:str

@pytest.fixture(scope="function")
def simple_context(user_session:Session):
  utils.common_error_check(utils.new_project(user_session,"test","notice","data"))
  project_id = get_project_id(user_session)
  utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,1,100))
  keycards = utils.keycard_list(user_session).json()
  assert len(keycards) == 1
  secret_id,secret_key = get_secret_info(user_session)
  yield Context(
      keycard_id=keycards[0]["id"],
      key_code=keycards[0]["code"],
      project_id=project_id,
      secret_id=secret_id,
      secret_key=secret_key
    )
  utils.common_error_check(utils.delete_keycard(user_session,keycards[0]["id"]))
  utils.common_error_check(utils.delete_project(user_session,project_id))



@pytest.fixture(scope="function")
def five_seconds_context(user_session:Session):
  utils.common_error_check(utils.new_project(user_session,"test","notice","data"))
  project_id = get_project_id(user_session)
  utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,1,5))
  keycards = utils.keycard_list(user_session).json()
  assert len(keycards) == 1
  secret_id,secret_key = get_secret_info(user_session)
  yield Context(
      keycard_id=keycards[0]["id"],
      key_code=keycards[0]["code"],
      project_id=project_id,
      secret_id=secret_id,
      secret_key=secret_key
    )
  utils.common_error_check(utils.delete_keycard(user_session,keycards[0]["id"]))
  utils.common_error_check(utils.delete_project(user_session,project_id))


def test_simple(simple_context:Context):
  kami = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  assert kami.login(simple_context["key_code"],"one"),kami.errorCode
  time.sleep(1)
  for i in range(5):
    assert kami.tick(),kami.errorCode
    time.sleep(1)
  assert kami.logout(),kami.errorCode


def test_active(user_session:Session,simple_context:Context):
  kami = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  assert kami.login(simple_context["key_code"],"one"),kami.errorCode
  time.sleep(1)
  assert kami.tick(),kami.errorCode
  time.sleep(1)
  utils.common_error_check(utils.update_account_active_from_key_code(user_session,simple_context["key_code"],False))
  assert kami.tick() == False,kami.errorCode
  assert kami.errorCode == keyi_kami.ErrorCode.kAccountSuspended.value
  utils.common_error_check(utils.update_account_active_from_key_code(user_session,simple_context["key_code"],True))

def test_login_session_limit(simple_context:Context):
  one_kami = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  two_kami = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  assert one_kami.login(simple_context["key_code"],"one"),one_kami.errorCode
  assert two_kami.login(simple_context["key_code"],"two") == False,two_kami.errorCode
  assert two_kami.errorCode == keyi_kami.ErrorCode.kTooManyDevice.value
  assert one_kami.logout(),one_kami.errorCode
  assert two_kami.login(simple_context["key_code"],"two"),two_kami.errorCode
  assert two_kami.tick(),two_kami.errorCode
  assert two_kami.logout(),two_kami.errorCode

def test_timestamp(simple_context:Context):
  kami = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  assert kami.login(simple_context["key_code"],"one",None,20) == False,kami.errorCode
  assert kami.errorCode == keyi_kami.ErrorCode.kInvalidTimestamp.value, kami.errorCode
  assert kami.login(simple_context["key_code"],"one"),kami.errorCode
  assert kami.logout(),kami.errorCode


def test_keycard_expired(five_seconds_context:Context):
  session = keyi_kami.Session(five_seconds_context["secret_id"],five_seconds_context["secret_key"],five_seconds_context["project_id"])
  assert session.login(five_seconds_context["key_code"],"one"),session.errorCode
  for i in range(3):
    assert session.tick(),session.errorCode
    time.sleep(1)
  time.sleep(3)
  assert session.tick() == False,session.errorCode
  assert session.errorCode == keyi_kami.ErrorCode.kAccountBalanceNotEnough.value, session.errorCode


# 测试卡密到期时间
def test_keycard_expired_date(five_seconds_context:Context):
  session = keyi_kami.Session(five_seconds_context["secret_id"],five_seconds_context["secret_key"],five_seconds_context["project_id"])
  assert session.login(five_seconds_context["key_code"],"one"),session.errorCode
  assert abs(session.balance - 5) <= 2
  assert session.logout(),session.errorCode

def test_project_notice_and_data(simple_context:Context):
  session = keyi_kami.Session(simple_context["secret_id"],simple_context["secret_key"],simple_context["project_id"])
  assert session.login(simple_context["key_code"],"one"),session.errorCode
  assert session.notice == "notice"
  assert session.data == "data"
  assert session.logout(),session.errorCode



