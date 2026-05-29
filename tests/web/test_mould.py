
import pytest
from session import Session
import utils

def NewMould(user_session:Session):
  r = utils.new_mould(user_session,
                      "test","test",utils.MouldType.kMinute,30,1)
  return r

@pytest.mark.order(21)
def test_NewMould(user_session:Session):
  r = NewMould(user_session)
  assert r.status_code == 200, r.text



@pytest.mark.order(22)
def test_list(user_session:Session):
  r = utils.mould_list(user_session)
  assert r.status_code == 200, r.text
  data = r.json()
  assert len(data)  == 1

@pytest.mark.order(23)
def test_NewMouldLimit(user_session:Session):
  for i in range(49):
    test_NewMould(user_session)
  r = NewMould(user_session)
  assert r.status_code == 403, r.text
  data = utils.mould_list(user_session).json()
  assert len(data) == 50
  

@pytest.mark.order(24)
def test_delete(user_session:Session):
  data = utils.mould_list(user_session).json()
  for item in data:
    r = utils.delete_mould(user_session,item["id"])
    assert r.status_code == 200, r.text


if __name__ == "__main__":
  pytest.main()