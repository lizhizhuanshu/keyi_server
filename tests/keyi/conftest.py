
from session import Session
import utils

def get_project_id(session:Session):
  r = utils.project_list(session)
  data = r.json()
  assert len(data) == 1
  project_id = data[0]["id"]
  return project_id

def get_secret_info(session:Session):
  r = utils.get_info(session)
  assert r.status_code == 200, r.text
  data = r.json()
  return data["secretId"],data["secretKey"]


