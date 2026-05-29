
import requests

class Session:
  def __init__(self, host: str):
    self.host = host
    self.session = requests.Session()
  
  def get(self, path: str, **kwargs):
    return self.session.get(self.host + path, **kwargs)
  
  def post(self, path: str, **kwargs):
    return self.session.post(self.host + path, **kwargs)
  
  def put(self, path: str, **kwargs):
    return self.session.put(self.host + path, **kwargs)
  
  def delete(self, path: str, **kwargs):
    return self.session.delete(self.host + path, **kwargs)
  
  def patch(self,path:str, **kwargs):
    return self.session.patch(self.host + path, **kwargs)
  
  def SetAccessToken(self, access_token: str):
    self.session.headers['Authorization'] = 'Bearer ' + access_token
    