# 科益网络验证

## 编译

### 依赖

- CMake >= 3.20
- GCC >= 13（需要 C++20 支持）
- Drogon 框架
- libz, jsoncpp, openssl, uuid, sqlite3, brotli, yaml-cpp
- PostgreSQL（可选）
- Redis（可选）

### Ubuntu 22.04+ 安装依赖

```bash
sudo apt-get install -y libz-dev libjsoncpp-dev libssl-dev uuid-dev \
  libsqlite3-dev libbrotli-dev libyaml-cpp-dev cmake g++ make
```

### 编译 Drogon

```bash
git clone https://github.com/drogonframework/drogon.git /tmp/drogon_src
cd /tmp/drogon_src && git submodule update --init --recursive
cmake -B /tmp/drogon_build -S /tmp/drogon_src \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF
cmake --build /tmp/drogon_build -j$(nproc)
sudo cmake --install /tmp/drogon_build
sudo ldconfig
```

### 编译项目

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## 部署

### 安装到系统

```bash
sudo cmake --install build
```

该命令会：
- 将 `keyi_server` 可执行文件安装到 `/usr/local/keyikami/`
- 将 `script/keyi.py` 安装到 `/usr/local/keyikami/`
- 将 `keyikami.service` 安装到 `/etc/systemd/system/`
- 自动 reload systemd 并启动服务

### systemd 服务管理

```bash
# 启动
systemctl start keyikami

# 停止
systemctl stop keyikami

# 重启
systemctl restart keyikami

# 查看状态
systemctl status keyikami

# 开机自启
systemctl enable keyikami

# 查看日志
journalctl -u keyikami -f
```

## 配置

服务启动时需要一个 YAML 配置文件（基于 Drogon 框架的配置格式）。参考 `example.config.json` 获取完整配置示例。

### 运行方式

```bash
# 默认加载 ../config.yaml
./keyi_server

# 指定配置文件
./keyi_server /path/to/config.yaml
```

### 关键配置项

#### 监听端口

```yaml
listeners:
  - address: "0.0.0.0"
    port: 80
    https: false
  - address: "0.0.0.0"
    port: 443
    https: true
    cert: "/path/to/cert.pem"
    key: "/path/to/key.pem"
```

#### 数据库

```yaml
db_clients:
  - rdbms: postgresql
    host: "127.0.0.1"
    port: 5432
    dbname: "keyi"
    user: "postgres"
    passwd: "password"
    number_of_connections: 4
```

#### Redis

```yaml
redis_clients:
  - host: "127.0.0.1"
    port: 6379
    passwd: ""
    db: 0
    number_of_connections: 2
```

#### 应用配置

```yaml
app:
  number_of_threads: 4
  log:
    log_path: "/var/log/keyikami/"
    log_level: "INFO"
```

### 目录结构

部署后的目录结构：

```
/usr/local/keyikami/
├── keyi_server          # 可执行文件
├── config.yaml          # 配置文件（需手动放入）
└── keyi.py              # 辅助脚本

/etc/systemd/system/
└── keyikami.service     # systemd 服务文件
```

### 邮件配置

在配置文件的 `custom_config.smtp` 中设置 SMTP 参数：

```yaml
custom_config:
  smtp:
    server: "smtp.qq.com"
    port: 587
    from: "noreply@example.com"
    user: "noreply@example.com"
    passwd: "your_authorization_code"
```

## 邮件发送

项目内置 SMTPMail Drogon 插件，用于通过 SMTP 协议发送邮件，支持注册验证码、密码重置等场景。

### 前置要求

- 需要一个支持 SMTP 的邮箱服务（如 QQ 邮箱、163 邮箱、Gmail 等）
- 需要获取邮箱的 SMTP 授权码（非登录密码）
- 应用线程数至少为 2（邮件发送使用独立的 IO 线程）

```yaml
app:
  number_of_threads: 2
```

### 常见邮箱 SMTP 配置

| 邮箱 | 服务器 | 端口 | 说明 |
|------|--------|------|------|
| QQ 邮箱 | `smtp.qq.com` | 587 | 设置 → 账户 → 开启 SMTP → 获取授权码 |
| 163 邮箱 | `smtp.163.com` | 587 | 设置 → POP3/SMTP → 开启 → 设置授权密码 |
| Gmail | `smtp.gmail.com` | 587 | Google 账号 → 安全 → 应用专用密码 |
| Outlook | `smtp.office365.com` | 587 | 直接使用账号密码 |

### 使用示例

```cpp
#include "SMTPMail.h"

auto *mail = drogon::app().getPlugin<SMTPMail>();

mail->sendEmail(
    "smtp.qq.com",               // SMTP 服务器地址
    587,                          // 端口（STARTTLS）
    "noreply@example.com",        // 发件人地址
    "user@example.com",           // 收件人地址
    "验证码",                      // 邮件主题
    "您的验证码是：123456",        // 邮件内容
    "noreply@example.com",        // SMTP 用户名（通常与发件人相同）
    "authorization_code",         // SMTP 授权码
    false,                        // 是否 HTML 格式
    "科益平台",                    // 发件人昵称（可选）
    [](const std::string &result) {
        // 发送结果回调
        LOG_INFO << "Mail result: " << result;
    }
);
```
