
from enum import IntEnum
from typing import List

from requests import Response
from session import Session
import imaplib
import email
from email.header import decode_header
from email.utils import parsedate_to_datetime
import time
import re

class MouldType(IntEnum):
  kSecond = 0
  kMinute = 1
  kHour = 2
  kDay = 3
  kWeek = 4
  kMonth = 5
  kYear = 6
  kCount = 7




def get_latest_email(email_address, password, imap_server):
    # 连接到IMAP服务器
    imap = imaplib.IMAP4_SSL(imap_server)
    
    # 登录
    imap.login(email_address, password)
    
    # 选择收件箱
    imap.select("INBOX")
    
    # 搜索最新的邮件
    _, message_numbers = imap.search(None, "ALL")
    if len(message_numbers) == 0:
      return None
    latest_email_id = message_numbers[0].split()[-1]
    
    # 获取邮件内容
    _, msg_data = imap.fetch(latest_email_id, "(RFC822)")
    email_body = msg_data[0][1]
    
    # 解析邮件内容
    email_message = email.message_from_bytes(email_body)
    # 获取主题
    subject, encoding = decode_header(email_message["Subject"])[0]
    if encoding == "unknown-8bit":
       encoding = "utf-8"
    if isinstance(subject, bytes):
        subject = subject.decode(encoding or "utf-8")
    
    # 获取发件人
    from_, encoding = decode_header(email_message.get("From"))[0]
    if encoding == "unknown-8bit":
      encoding = "utf-8"
    if isinstance(from_, bytes):
        from_ = from_.decode(encoding or "utf-8")

    # 获取邮件时间
    date_string = email_message["Date"]
    date = parsedate_to_datetime(date_string)

    # 获取正文
    if email_message.is_multipart():
        for part in email_message.walk():
            if part.get_content_type() == "text/plain":
                body = part.get_payload(decode=True).decode()
                break
    else:
        body = email_message.get_payload(decode=True).decode()
    
    # 关闭连接
    imap.close()
    imap.logout()
    
    return {"subject": subject, "from": from_, "body": body, "date": date}

def get_code_from_email(email_address, password, imap_server,send_time):
  email = get_latest_email(email_address, password, imap_server)
  while email is None or email["date"].timestamp() < send_time:
    time.sleep(1)
    email = get_latest_email(email_address, password, imap_server)
    assert time.time() - send_time < 60, "邮件超时"
  body:str = email["body"]
  # 使用正则表达式提取4位数字验证码
  code = re.search(r"\d{4}", body).group(0)
  return int(code)





def new_mould(session:Session,
    name:str,
    remark:str,
    type:MouldType,
    amount:int,
    session_limit:int):
  r = session.post("/mould",json={
    "name": name,
    "remark": remark,
    "type": type.value,
    "amount": amount,
    "session_limit" : session_limit
  })
  return r

def mould_list(session:Session):
  r = session.get("/mould/list")
  return r

def delete_mould(session:Session,
    id:int):
  r = session.delete(f"/mould/{id}")
  return r

def new_project(session:Session,
    name:str,
    notice:str,
    data:str,
    cloud_computing_id:int = None,
    account_init_mould_id:int = None):
  r = session.post("/project",json={
    "name": name,
    "notice": notice,
    "data": data,
    "cloud_computing_id": cloud_computing_id,
    "account_init_mould_id": account_init_mould_id
  })
  return r

def update_project(session:Session,
    id:int,
    name:str,
    notice:str,
    data:str):
  r = session.put(f"/project/{id}",json={
    "name": name,
    "notice": notice,
    "data": data,
  })
  return r



def project_list(session:Session):
  r = session.get("/project/list")
  return r

def delete_project(session:Session,
    id:int):
  r = session.delete(f"/project/{id}")
  return r

class ChargeType(IntEnum):
  COUNT = 1
  TIME = 2

def new_keycard(session:Session,
    name:str,
    project_id:int,
    session_limit:int,
    buildSum:int,
    amount:int,
    charge_type:ChargeType = ChargeType.TIME):
  r = session.post("/keycard",json={
    "name": name,
    "project_id": project_id,
    "session_limit": session_limit,
    "count": buildSum,
    "amount": amount,
    "charge_type": charge_type.value
  })
  return r

def keycard_list(session:Session):
  r = session.get("/keycard/list")
  return r

def delete_keycard(session:Session,
    id:int):
  r = session.delete(f"/keycard/{id}")
  return r

def delete_keycards(session:Session,
    ids:List[int]):
  r = session.delete("/keycard/list",json={
    "ids": ids
  })
  return r

def get_account_list(session:Session):
  return session.get("/account/list")

def get_account(session:Session,
    id:int):
  return session.get(f"/account/{id}")

def delete_account(session:Session,
    id:int):
  return session.delete(f"/account/{id}")

def update_account_active(session:Session,
    id:int,
    active:bool):
  n_active = 1 if active else 0
  r = session.patch(f"/account/{id}/activate/{n_active}")
  return r

def update_account_active_from_key_code(session:Session,
                                        key_code:str,
                                        active:bool):
  accounts = get_account_list(session).json()
  id = [account["id"] for account in accounts if account["username"] == key_code][0]
  print("id = ",id)
  return update_account_active(session,id,active)

def get_info(session:Session):
  r = session.get("/user/info")
  return r

def common_error_check(r:Response):
  assert r.status_code == 200, r.json()["message"]

def new_cloud_computing(session:Session,
    name:str,
    remark:str,
    code:str= None,
    env:str= None):
  r = session.post("/cloud",json={
    "name": name,
    "remark": remark,
    "code": code,
    "env": env
  })
  return r

def cloud_computing_list(session:Session):
  r = session.get("/cloud")
  return r

def delete_cloud_computing(session:Session,
    id:int):
  r = session.delete(f"/cloud/{id}")
  return r

def update_cloud_computing_env(session:Session,
    id:int,
    env:str):
  r = session.patch(f"/cloud/{id}/env",data=env)
  return r

def update_cloud_computing_code(session:Session,
    id:int,
    code:str):
  r = session.patch(f"/cloud/{id}/code",data=code)
  return r

