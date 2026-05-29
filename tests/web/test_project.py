
import pytest
from session import Session
import utils

def NewProject(user_session:Session):
  r = utils.new_project(user_session,
      "test","test","test")
  return r

@pytest.mark.order(11)
def test_NewProject(user_session:Session):
  r = NewProject(user_session)
  assert r.status_code == 200, r.text

@pytest.mark.order(12)
def test_update(user_session:Session):
  data = utils.project_list(user_session).json()
  r = utils.update_project(user_session,
                            data[0]["id"],"test1","test1","test1")
  assert r.status_code == 200, r.text
  data = utils.project_list(user_session).json()
  assert data[0]["name"] == "test1"
  assert data[0]["notice"] == "test1"
  assert data[0]["data"] == "test1"

@pytest.mark.order(13)
def test_list(user_session:Session):
  r = utils.project_list(user_session)
  assert r.status_code == 200, r.text
  data = r.json()
  assert len(data)  == 1

@pytest.mark.order(14)
def test_NewProjectLimit(user_session:Session):
  for i in range(49):
    test_NewProject(user_session)
  r = NewProject(user_session)
  assert r.status_code == 403, r.text
  data = utils.project_list(user_session).json()
  assert len(data) == 50

@pytest.mark.order(15)
def test_delete(user_session:Session):
  data = utils.project_list(user_session).json()
  for item in data:
    r = user_session.delete(f"/project/{item['id']}")
    utils.common_error_check(r)
  data = utils.project_list(user_session).json()
  assert len(data) == 0

if __name__ == "__main__":
  pytest.main()
