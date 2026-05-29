#!/bin/python3

import requests
import argparse
import yaml

port= 80

def reload_ssl():
  global port
  url = f"http://localhost:{port}/api/cmd/ssl/certificate"
  r = requests.post(url)
  assert r.status_code == 200, r.text
  print("reload ssl success")

def register_admin(username:str,password:str,nickname:str):
  print("register admin")
  global port
  url = f"http://localhost:{port}/api/user/register/admin"
  r = requests.post(url,json={
    "username": username,
    "password": password,
    "nickname": nickname
  })
  assert r.status_code == 200, r.json()
  print("register admin success")

def load_config():
    try:
        with open('config.yaml', 'r') as file:
            config = yaml.safe_load(file)
        print("成功加载配置文件")
        return config
    except FileNotFoundError:
        print("错误：找不到config.yaml文件")
        return None
    except yaml.YAMLError as e:
        print(f"错误：解析YAML文件时出错 - {e}")
        return None

def main():
  global port
  config = load_config()
  assert config 
  port = config["listeners"][0]["port"]

  parser = argparse.ArgumentParser(description="Keyi")
  subparsers = parser.add_subparsers(dest="command", help="可用命令")

  # 创建 register_admin 子命令
  register_parser = subparsers.add_parser("register_admin", help="注册管理员")
  register_parser.add_argument("--username", required=True, help="用户名")
  register_parser.add_argument("--password", required=True, help="密码")
  register_parser.add_argument("--nickname", required=True, help="昵称")

  # 创建 reload_ssl 子命令
  reload_parser = subparsers.add_parser("reload_ssl", help="重新加载SSL")

  args = parser.parse_args()

  if args.command == "register_admin":
      register_admin(args.username, args.password, args.nickname)
  elif args.command == "reload_ssl":
      reload_ssl()
  else:
      parser.print_help()

if __name__ == "__main__":
  main()



