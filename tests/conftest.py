
import time
from dotenv import load_dotenv
import os
from session import Session
import pytest
from utils import get_code_from_email

load_dotenv()

session = Session(os.getenv('TEST_SERVER_HOST'))


def register():
  now_time = int(time.time())
  r = session.post("/user/register/code",json = {
    "email": os.getenv('TEST_EMAIL')
  })
  assert r.status_code == 200, r.text
  code = get_code_from_email(os.getenv('TEST_EMAIL'),os.getenv('TEST_EMAIL_PASSWORD'),os.getenv('TEST_IMAP_SERVER'),now_time)
  r = session.post("/user/register",json = {
    "username": os.getenv('TEST_EMAIL'),
    "password": os.getenv('TEST_PASSWORD'),
    "nickname": os.getenv('TEST_NICKNAME'),
    "code": code
  })
  assert r.status_code == 200, r.text

def unregister():
  r = session.delete("/user/unregister",json={
    "password": os.getenv('TEST_PASSWORD')
  })
  assert r.status_code == 200, r.text
  r = session.post("/user/login",json = {
    "username": os.getenv('TEST_EMAIL'),
    "password": os.getenv('TEST_PASSWORD')
  })
  assert r.status_code == 401, r.text

def login():
  r = session.post("/user/login",json = {
    "username": os.getenv('TEST_EMAIL'),
    "password": os.getenv('TEST_PASSWORD')
  })
  assert r.status_code == 200, r.text
  data = r.json()
  data = data['data']
  assert data['username'] == os.getenv('TEST_EMAIL')
  assert data['nickname'] == os.getenv('TEST_NICKNAME')
  assert 'accessToken' in data
  assert 'refreshToken' in data
  session.SetAccessToken(data['accessToken'])

@pytest.fixture(scope="session")
def user_session():
  print("create account")
  register()
  print("login")
  login()
  yield session
  print("unregister")
  unregister()


if __name__ == '__main__':
  print(get_code_from_email(os.getenv('TEST_EMAIL'),os.getenv('TEST_EMAIL_PASSWORD'),os.getenv('TEST_IMAP_SERVER'),0))



