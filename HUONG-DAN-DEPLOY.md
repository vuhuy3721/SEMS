# Hướng Dẫn Deploy Hệ Thống Gọi Điện Tự Động SEMS

## Mục tiêu tài liệu

Tài liệu này dành cho người **chưa biết gì về SEMS** nhưng vẫn cần cài được hệ thống hoàn chỉnh để:

- nhận HTTP request qua API
- đưa request vào queue
- để SEMS gọi SIP outbound
- phát file âm thanh khi đầu bên kia nghe máy
- test bằng softphone Android `MizuDroid`

Tài liệu này mô tả cách dựng môi trường đơn giản nhất:

- **SEMS + api_call_trigger** trên 1 máy Linux
- **Asterisk** trên 1 máy Linux hoặc cùng máy đó
- **MizuDroid** trên điện thoại Android, đăng ký vào Asterisk

## Kiến trúc triển khai

Luồng hoạt động:

```text
HTTP API -> Python API Server -> queue file -> SEMS api_call_trigger -> SIP INVITE -> Asterisk -> MizuDroid
```

Trong hệ thống này:

- **SEMS** chịu trách nhiệm tạo và điều khiển cuộc gọi outbound
- **Python API server** chịu trách nhiệm nhận HTTP request
- **Asterisk** chịu trách nhiệm làm SIP registrar/PBX để softphone đăng ký
- **MizuDroid** là softphone nhận cuộc gọi

## Mô hình lab tối thiểu được khuyên dùng

### Máy chủ Linux

Chạy:

- SEMS
- Python API server
- Asterisk

### Điện thoại Android

Chạy:

- MizuDroid

### Port được khuyên dùng

- SEMS SIP: `5060`
- Asterisk SIP: `5062` nếu chạy cùng máy với SEMS
- Python API: `8080`
- Asterisk RTP: `30000-30100`
- SEMS RTP: mặc định từ config SEMS

Nếu Asterisk chạy máy khác, có thể để Asterisk dùng `5060`.

## Yêu cầu hệ thống

### Linux server

- Ubuntu 22.04 hoặc 24.04 khuyên dùng
- RAM tối thiểu 2 GB
- quyền `sudo`
- internet để cài package

### Android phone

- đã cài `MizuDroid`
- cùng mạng với server hoặc có route tới Asterisk

## Phần 1: Cài dependency trên Linux

```bash
sudo apt update
sudo apt install -y \
  git \
  cmake \
  build-essential \
  python3 \
  python3-pip \
  python3-dev \
  libpython3-dev \
  asterisk \
  curl \
  sngrep
```

Cài Python package cho API server:

```bash
pip3 install flask pythonjsonlogger --break-system-packages
```

## Phần 2: Lấy source code

```bash
git clone <repo-url> /opt/sems-notification
cd /opt/sems-notification
```

Nếu bạn đang copy từ máy hiện tại thì chỉ cần chép nguyên repo sang máy mới.

## Phần 3: Build và install SEMS + api_call_trigger

```bash
cd /opt/sems-notification
mkdir -p build_user
cd build_user
cmake -DSEMS_USE_PYTHON=ON ..
make -j$(nproc)
sudo cmake --install .
```

## Phần 4: Áp cấu hình live nhanh

Repo đã có sẵn script hỗ trợ chuẩn hóa config:

```bash
cd /opt/sems-notification
sudo bash runtime/apply-live-config.sh
```

Script này sẽ:

- sửa `/etc/sems/sems.conf`
- đảm bảo có `/etc/sems/etc/api_call_trigger.conf`
- đảm bảo có `/etc/sems/etc/ivr_system.conf`
- tạo `/var/spool/sems/api_queue`
- cấu hình IVR mặc định dùng file có sẵn của SEMS:
  - `/usr/local/lib/sems/audio/default_en.wav`

## Phần 5: Kiểm tra artifact sau install

Chạy các lệnh sau:

```bash
ls -la /usr/local/lib/sems/plug-in/api_call_trigger.so
ls -la /usr/local/lib/sems/apps/api_call_trigger/
ls -la /etc/sems/etc/api_call_trigger.conf
ls -la /etc/sems/etc/ivr_system.conf
ls -la /var/spool/sems/api_queue
```

Nếu thiếu một trong các file trên thì không nên chạy tiếp.

## Phần 6: Cấu hình `/etc/sems/sems.conf`

Sau khi chạy script, block quan trọng trong file này phải giống như sau:

```ini
plugin_path=/usr/local/lib/sems/plug-in/
plugin_config_path=/etc/sems/etc/

load_plugins=wav;gsm;ilbc;api_call_trigger
application=api_call_trigger

fork=no
stderr=yes
loglevel=3
```

Kiểm tra nhanh:

```bash
grep -E '^(plugin_path|plugin_config_path|load_plugins|application|fork|stderr|loglevel)=' /etc/sems/sems.conf
```

## Phần 7: Nội dung `/etc/sems/etc/api_call_trigger.conf`

File này là config chính của module:

```ini
# SEMS configuration for the api_call_trigger module

queue_directory=/var/spool/sems/api_queue
queue_path=/var/spool/sems/api_queue

poll_interval_ms=1000
call_timeout_sec=30
max_retry_attempts=3

api_port=8080
auth_enabled=true
auth_token=your_secret_token_here
```

### Ý nghĩa

- `queue_directory`: nơi SEMS đọc queue
- `queue_path`: nơi API server ghi queue
- `poll_interval_ms`: SEMS quét queue mỗi 1 giây
- `call_timeout_sec`: timeout gọi
- `max_retry_attempts`: số lần retry
- `api_port`: cổng HTTP API
- `auth_enabled`: bật/tắt Bearer token
- `auth_token`: token gọi API

## Phần 8: Nội dung `/etc/sems/etc/ivr_system.conf`

File này điều khiển audio mặc định:

```ini
default_audio_file=/usr/local/lib/sems/audio/default_en.wav
audio_path=/usr/local/lib/sems/audio/
fallback_audio_file=/usr/local/lib/sems/audio/default_en.wav
max_playback_duration=60
log_audio_access=true
enable_format_conversion=false
audio_format_order=wav,mp3
cache_audio_files=false
log_level=INFO
```

### Ý nghĩa

- nếu không chỉ định file IVR riêng, hệ thống sẽ phát:
  - `/usr/local/lib/sems/audio/default_en.wav`
- nếu file requested không tồn tại, fallback cũng là file này

## Phần 9: Cấu hình Asterisk tối thiểu

Nếu Asterisk chạy cùng máy với SEMS, dùng `5062` để tránh đụng port `5060` của SEMS.

### `/etc/asterisk/rtp.conf`

```ini
[general]
rtpstart=30000
rtpend=30100
```

### `/etc/asterisk/pjsip.conf`

Ví dụ cấu hình tối thiểu:

```ini
[global]
type=global
endpoint_identifier_order=ip,username,anonymous

[transport-udp]
type=transport
protocol=udp
bind=0.0.0.0:5062

[1001]
type=endpoint
context=from-internal
disallow=all
allow=ulaw,alaw,gsm
auth=1001
aors=1001
direct_media=no
force_rport=yes
rewrite_contact=yes
rtp_symmetric=yes

[1001]
type=auth
auth_type=userpass
username=1001
password=123456

[1001]
type=aor
max_contacts=1
remove_existing=yes

[sems-in]
type=endpoint
transport=transport-udp
context=from-sems
disallow=all
allow=ulaw,alaw,gsm
direct_media=no

[sems-in]
type=identify
endpoint=sems-in
match=10.12.10.61
```

### `/etc/asterisk/extensions.conf`

```ini
[from-internal]
exten => 600,1,Answer()
 same => n,Playback(demo-congrats)
 same => n,Hangup()

[from-sems]
exten => 1001,1,NoOp(Call from SEMS to extension 1001)
 same => n,Dial(PJSIP/1001,30)
 same => n,Hangup()
```

### Restart Asterisk

```bash
sudo systemctl restart asterisk
sudo asterisk -rvvv
```

## Phần 10: Cấu hình MizuDroid

Trên Android, tạo SIP account:

- Username: `1001`
- Auth username: `1001`
- Password: `123456`
- Domain/Server: `<IP_ASTERISK>`
- Port: `5062` nếu Asterisk chạy cùng máy với SEMS
- Transport: `UDP`

Nếu Asterisk chạy máy riêng và nghe `5060`, dùng port `5060`.

### Điều cần thấy

- MizuDroid báo `Registered`

Kiểm tra trên Asterisk:

```bash
sudo asterisk -rx "pjsip show contacts"
sudo asterisk -rx "pjsip show endpoint 1001"
```

## Phần 11: Chạy SEMS

```bash
sems -f /etc/sems/sems.conf -E
```

Bạn cần thấy log kiểu:

- `Application 'api_call_trigger' registered`
- `ApiCallTrigger module loaded successfully`
- `SEMS 2.1.0 started`

## Phần 12: Chạy API server

Repo có sẵn helper script:

```bash
cd /opt/sems-notification
bash runtime/run-live-api-server.sh
```

Hoặc chạy trực tiếp:

```bash
export PYTHONPATH=/usr/local/lib/sems/apps
python3 -m api_call_trigger.api_server
```

## Phần 13: Test health và metrics

```bash
curl http://127.0.0.1:8080/health
curl http://127.0.0.1:8080/metrics
```

## Phần 14: Gọi thử tới softphone

Nếu Asterisk là `10.12.20.182:5060`, gửi:

```bash
curl -X POST http://127.0.0.1:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination":"sip:1001@10.12.20.182:5060"}'
```

Nếu Asterisk chạy cùng máy và nghe `5062`, dùng:

```bash
curl -X POST http://127.0.0.1:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination":"sip:1001@<IP_ASTERISK>:5062"}'
```

## Phần 15: Kỳ vọng khi test thành công

Luồng đúng là:

1. API trả `202 Accepted`
2. file queue được tạo trong `/var/spool/sems/api_queue`
3. SEMS đọc queue
4. SEMS gửi `INVITE` ra Asterisk
5. Asterisk route tới extension `1001`
6. MizuDroid đổ chuông
7. nghe máy
8. SEMS phát file:
   - `/usr/local/lib/sems/audio/default_en.wav`
9. phát xong thì SEMS tự gửi `BYE`

## Phần 16: Log nào cho thấy hệ thống OK

### Trên SEMS

Bạn muốn thấy các log này:

- `Processing queue file:`
- `Parsed destination:`
- `Created call session`
- `ApiCallTriggerSession::onStart called`
- `Sending to <IP_ASTERISK:PORT> <INVITE ...>`
- `Received reply: 180 Ringing`
- `Received reply: 200 OK`
- `ApiCallTriggerCalleeSession::onSessionStart called`
- `Successfully loaded audio file`
- `Audio set as output for session`

### Trên Asterisk

Bạn muốn thấy:

- INVITE từ SEMS
- rung tới extension `1001`
- `200 OK`

### Trên điện thoại

Bạn muốn thấy:

- MizuDroid đổ chuông
- nghe được audio mặc định của SEMS

## Phần 17: Nếu muốn thay bằng file IVR riêng

Tạo file WAV riêng, ví dụ:

```bash
sudo cp /path/to/goi-cuoc.wav /usr/local/lib/sems/audio/goi-cuoc.wav
```

Sửa `/etc/sems/etc/ivr_system.conf`:

```ini
default_audio_file=/usr/local/lib/sems/audio/goi-cuoc.wav
fallback_audio_file=/usr/local/lib/sems/audio/goi-cuoc.wav
```

Khởi động lại SEMS:

```bash
sudo pkill -f 'sems -f /etc/sems/sems.conf -E'
sems -f /etc/sems/sems.conf -E
```

## Phần 18: Service hóa cho production

### systemd cho API server

Tạo `/etc/systemd/system/sems-api-call-trigger.service`

```ini
[Unit]
Description=SEMS API Call Trigger HTTP Server
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory=/opt/sems-notification
Environment=PYTHONPATH=/usr/local/lib/sems/apps
ExecStart=/usr/bin/python3 -m api_call_trigger.api_server
Restart=always
RestartSec=3

[Install]
WantedBy=multi-user.target
```

Enable:

```bash
sudo systemctl daemon-reload
sudo systemctl enable sems-api-call-trigger
sudo systemctl start sems-api-call-trigger
```

### systemd cho SEMS

Tạo `/etc/systemd/system/sems.service`

```ini
[Unit]
Description=SIP Express Media Server
After=network.target

[Service]
Type=simple
User=root
ExecStart=/usr/local/sbin/sems -f /etc/sems/sems.conf -E
Restart=always
RestartSec=3

[Install]
WantedBy=multi-user.target
```

Enable:

```bash
sudo systemctl daemon-reload
sudo systemctl enable sems
sudo systemctl start sems
```

## Phần 19: Checklist deploy thành công

- [ ] `api_call_trigger.so` có trong `/usr/local/lib/sems/plug-in/`
- [ ] `/etc/sems/sems.conf` có `application=api_call_trigger`
- [ ] `load_plugins=wav;gsm;ilbc;api_call_trigger`
- [ ] `/etc/sems/etc/api_call_trigger.conf` tồn tại
- [ ] `/etc/sems/etc/ivr_system.conf` tồn tại
- [ ] `/var/spool/sems/api_queue` tồn tại
- [ ] Asterisk đã cấu hình extension `1001`
- [ ] MizuDroid đã `Registered`
- [ ] `curl /health` trả OK
- [ ] gọi API trả `202`
- [ ] Asterisk nhận INVITE
- [ ] điện thoại đổ chuông
- [ ] nghe được file audio

## Phần 20: Troubleshooting nhanh

### Không gọi ra Asterisk

Kiểm tra:

```bash
grep -E 'Processing queue file|Created call session|INVITE|200 OK|180 Ringing' /tmp/sems.log
```

### API trả 401

Token sai:

```bash
cat /etc/sems/etc/api_call_trigger.conf
```

### MizuDroid không đổ chuông

Kiểm tra:

```bash
sudo asterisk -rx "pjsip show contacts"
```

### Có chuông nhưng không nghe audio

Kiểm tra file:

```bash
ls -la /usr/local/lib/sems/audio/default_en.wav
cat /etc/sems/etc/ivr_system.conf
```

Kiểm tra log playback:

```bash
grep -E 'IVRHandler|loaded audio|Audio set as output' /tmp/sems.log
```

## Kết luận

Với hướng dẫn này, người chưa biết SEMS vẫn có thể dựng được hệ thống đầy đủ theo mô hình dễ hiểu nhất:

- Asterisk làm registrar/PBX
- SEMS làm engine gọi outbound + phát audio
- Python server làm HTTP API
- MizuDroid làm softphone nhận cuộc gọi

Đây là mô hình lab ổn định nhất để triển khai, test và demo hệ thống tư vấn gói cước tự động.
