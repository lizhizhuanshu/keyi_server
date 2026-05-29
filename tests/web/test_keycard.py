
import pytest
from session import Session
import utils

def get_project_mould_id(session:Session):
  r = utils.project_list(session)
  data = r.json()
  assert len(data) == 1
  project_id = data[0]["id"]
  r = utils.mould_list(session)
  data = r.json()
  assert len(data) == 1
  mould_id = data[0]["id"]
  return project_id,mould_id

def now_keycard_count(session:Session):
  r = utils.keycard_list(session)
  assert r.status_code == 200, r.text
  data = r.json()
  return len(data)

def get_keycard_list(session:Session):
  r = utils.keycard_list(session)
  assert r.status_code == 200, r.text
  data = r.json()
  return data

def test_main(user_session:Session):
  utils.common_error_check(utils.new_project(user_session,"test","test","test"))
  utils.common_error_check(utils.new_mould(user_session,"test","test",utils.MouldType.kCount,30,1))
  project_id,mould_id = get_project_mould_id(user_session)
  #test new keycard
  assert now_keycard_count(user_session) == 0
  utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,1,100))
  print(get_keycard_list(user_session))
  assert now_keycard_count(user_session) == 1
  #test delete keycard
  keycards = get_keycard_list(user_session)
  utils.common_error_check(utils.delete_keycard(user_session,keycards[0]["id"]))
  assert now_keycard_count(user_session) == 0
  #test new keycards
  utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,10,100))
  assert now_keycard_count(user_session) == 10
  #test delete keycards
  keycards = get_keycard_list(user_session)
  ids = [item["id"] for item in keycards]
  utils.common_error_check(utils.delete_keycards(user_session,ids))
  assert now_keycard_count(user_session) == 0
  #test new keycard limit
  r = utils.new_keycard(user_session,"test",project_id,1,101,100)
  assert r.status_code == 400, r.text
  assert now_keycard_count(user_session) == 0
  #test new keycard limit x
  for i in range(50):
    utils.common_error_check(utils.new_keycard(user_session,"test",project_id,1,100,100))
  assert now_keycard_count(user_session) == 5000
  r = utils.new_keycard(user_session,"test",project_id,1,1,100)
  assert r.status_code == 403, r.text
  assert now_keycard_count(user_session) == 5000
  keycards = get_keycard_list(user_session)
  ids = [item["id"] for item in keycards]
  utils.common_error_check(utils.delete_keycards(user_session,ids))
  assert now_keycard_count(user_session) == 0
  utils.common_error_check(utils.delete_mould(user_session,mould_id))
  utils.common_error_check(utils.delete_project(user_session,project_id))







  



  

