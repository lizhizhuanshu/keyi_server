
from session import Session
import utils
import keyi.keyi_kami as keyi_kami
from conftest import get_project_id,get_secret_info
import pytest

from typing import TypedDict

class CloudContext(TypedDict):
  keycard_id:int
  key_code:str
  project_id:int
  secret_id:str
  secret_key:str
  cloud_computing_id:int

def get_cloud_computing_id(user_session:Session):
  clouds = utils.cloud_computing_list(user_session).json()
  assert len(clouds) == 1
  return clouds[0]["id"]

@pytest.fixture(scope="function")
def cloud_context(user_session:Session):
  utils.common_error_check(utils.new_cloud_computing(user_session,"test","notice"))
  cloud_computing_id = get_cloud_computing_id(user_session)
  utils.common_error_check(utils.new_project(user_session,"test","notice","data",cloud_computing_id))
  project_id = get_project_id(user_session)
  utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,1,100))
  keycards = utils.keycard_list(user_session).json()
  assert len(keycards) == 1
  secret_id,secret_key = get_secret_info(user_session)
  yield CloudContext(
      keycard_id=keycards[0]["id"],
      key_code=keycards[0]["code"],
      project_id=project_id,
      secret_id=secret_id,
      secret_key=secret_key,
      cloud_computing_id=cloud_computing_id
    )
  utils.common_error_check(utils.delete_keycard(user_session,keycards[0]["id"]))
  utils.common_error_check(utils.delete_project(user_session,project_id))
  utils.common_error_check(utils.delete_cloud_computing(user_session,cloud_computing_id))

def test_cloud_computing_value(user_session:Session,cloud_context:CloudContext):
  env = """
  {
    "name": "lizhi",
    "age": 18
  }
  """
  utils.common_error_check(utils.update_cloud_computing_env(user_session,cloud_context["cloud_computing_id"],env))
  kami = keyi_kami.Session(cloud_context["secret_id"],cloud_context["secret_key"],cloud_context["project_id"])
  assert kami.login(cloud_context["key_code"],"test"),kami.errorCode
  values = kami.getValue("name","age")
  assert values[0] == "lizhi"
  assert values[1] == 18
  assert kami.setValue(name="test",age=20)
  values = kami.getValue("name","age")
  assert values[0] == "test"
  assert values[1] == 20
  assert kami.logout()

  env = """
  {
    "name": "test",
    "age": 22
  }
  """
  utils.common_error_check(utils.update_cloud_computing_env(user_session,cloud_context["cloud_computing_id"],env))
  assert kami.login(cloud_context["key_code"],"test"),kami.errorCode
  values = kami.getValue("name","age")
  assert values[0] == "test"
  assert values[1] == 22
  assert kami.logout()

def test_cloud_computing_function(user_session:Session,cloud_context:CloudContext):
  code = """
  local M = {}
  function M.add(one,two)
    return one + two
  end

  function M.setEnv(key,value)
    env[key] = value
  end

  function M.sub(one,two)
    return one - two
  end

  function M.shift(one,two)
    return one + 10,two + 20
  end

  return M
  """
  utils.common_error_check(utils.update_cloud_computing_code(user_session,cloud_context["cloud_computing_id"],code))
  kami = keyi_kami.Session(cloud_context["secret_id"],cloud_context["secret_key"],cloud_context["project_id"])
  assert kami.login(cloud_context["key_code"],"test"),kami.errorCode
  result = kami.call("add",1,2)
  assert result[0] == 3
  kami.call("setEnv","name","test")
  kami.call("setEnv","age",20)
  name,age = kami.getValue("name","age")
  assert name == "test"
  assert age == 20
  assert kami.setValue(two=55)
  result = kami.call("sub",100,55)
  assert result[0] == 45
  one,two = kami.call("shift",1,2)
  assert one == 11
  assert two == 22
  assert kami.logout()


def test_cloud_config(cloud_context:CloudContext):
  kami = keyi_kami.Session(cloud_context["secret_id"],cloud_context["secret_key"],cloud_context["project_id"])
  assert kami.login(cloud_context["key_code"],"test"),kami.errorCode
  config = kami.getConfig()
  assert config == ""
  assert kami.setConfig("test")
  assert kami.getConfig() == "test"
  assert kami.setConfig(" " * 4096)
  assert kami.setConfig(" " * 4097) == False
  assert kami.errorCode == keyi_kami.ErrorCode.kExtraDataTooLong;
  assert kami.logout()
