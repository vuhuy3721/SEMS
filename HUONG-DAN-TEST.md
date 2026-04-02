# Hướng Dẫn Test Hệ Thống Gọi Điện Tự Động SEMS

## Mục Lục
1. Tổng quan
2. Trạng thái hiện tại của server
3. Bạn cần hiểu đúng về softphone và SEMS
4. Điều kiện để test end-to-end
5. Chuẩn bị softphone
6. Cấu hình SEMS đúng để test
7. Quy trình test theo từng mức
8. Checklist sẵn sàng gọi
9. Troubleshooting

## Tổng quan

Hệ thống này được thiết kế để:

- nhận HTTP request để trigger cuộc gọi
- đưa request vào queue
- để SEMS xử lý và thực hiện cuộc gọi SIP outbound
- phát IVR/audio trong cuộc gọi
- theo dõi log và metrics

Hiện tại hệ thống đã đạt mức có thể test end-to-end theo mô hình:

- Python API nhận request
- ghi queue file
- SEMS đọc queue và gọi SIP outbound
- Asterisk nhận cuộc gọi và route tới softphone
- khi softphone nghe máy, SEMS phát file audio mặc định

Tài liệu này mô tả:

- cách test từng lớp của hệ thống
- cách test end-to-end với Asterisk và softphone
- các điểm cần kiểm tra khi không nghe được audio hoặc không đổ chuông

## Trạng thái hiện tại của server

### Kết quả kiểm tra thực tế

Đã kiểm tra trên máy hiện tại và ghi nhận:

- `/usr/local/lib/sems/plug-in/api_call_trigger.so` đã được cài
- `/usr/local/lib/sems/apps/api_call_trigger/` đã có runtime Python files cần thiết
- `/etc/sems/etc/api_call_trigger.conf` và `/etc/sems/etc/ivr_system.conf` đã được dùng bởi runtime
- `/var/spool/sems/api_queue` được dùng làm queue chung cho API server và SEMS
- SEMS đã gửi được:
  - `INVITE`
  - nhận `100 Trying`
  - nhận `180 Ringing`
  - nhận `200 OK`
  - gửi `ACK`
- Asterisk đã nhận và answer cuộc gọi
- IVR handler đã load và attach file audio mặc định:
  - `/usr/local/lib/sems/audio/default_en.wav`

### Kết luận readiness

**Kết luận: hệ thống hiện đã sẵn sàng để test gọi end-to-end qua Asterisk/PBX.**

Trạng thái hiện tại:

- gọi SIP outbound hoạt động
- phát audio mặc định hoạt động
- sau khi phát xong, hệ thống tự gửi `BYE`

Nói cách khác, hành vi hiện tại là:

1. nhận request API
2. tạo queue
3. gọi tới extension trên PBX/Asterisk
4. đầu bên kia answer
5. phát `default_en.wav`
6. phát xong thì tự cúp máy

## Bạn cần hiểu đúng về softphone và SEMS

### SEMS không phải là SIP registrar mặc định

Điểm rất quan trọng:

**SEMS không phải nơi bạn “tạo tài khoản softphone” theo kiểu extension như Asterisk/FreePBX mặc định.**

Vì vậy:

- bạn **không nên** cấu hình Linphone/Zoiper đăng ký trực tiếp vào SEMS như một PBX thông thường
- để tổng đài gọi tới softphone ổn định, bạn cần một **SIP registrar/PBX** hoặc hạ tầng SIP sẵn có

### Cách đúng để test softphone

Bạn có 2 hướng:

#### Hướng A: dùng hạ tầng SIP đang có

Nếu bạn đã có:

- Asterisk
- FreePBX
- Kamailio/OpenSIPS + registrar
- SIP trunk hoặc IP-PBX nội bộ

thì tạo extension trên hệ thống đó, rồi dùng softphone đăng ký vào đó.

Ví dụ:

- PBX IP: `192.168.1.10`
- extension: `1001`
- password: `123456`
- softphone đăng ký `sip:1001@192.168.1.10`
- SEMS sẽ gọi tới `sip:1001@192.168.1.10`

#### Hướng B: lab tối thiểu để test

Lab đơn giản nhất:

1. dựng Asterisk hoặc FreePBX nội bộ
2. tạo extension `1001`
3. đăng ký Linphone/Zoiper vào extension đó
4. cấu hình hệ thống SEMS gọi tới `sip:1001@<ip-pbx>`

Đây là cách test thực tế và đáng tin cậy nhất.

## Điều kiện để test end-to-end

Bạn chỉ nên chuyển sang test gọi thật khi các điều kiện sau đều đúng:

### Điều kiện 1: app plug-in có thể load bởi SEMS

Phải có file:

```bash
ls -la /usr/local/lib/sems/plug-in/api_call_trigger.so
```

Nếu file này không tồn tại, `application=api_call_trigger` trong `sems.conf` sẽ không đủ để SEMS chạy app đó.

### Điều kiện 2: app config runtime tồn tại

Phải có file:

```bash
ls -la /etc/sems/etc/api_call_trigger.conf
```

Nếu chưa có mà chỉ có `.dist`, tạo bằng:

```bash
sudo cp /etc/sems/etc/api_call_trigger.conf.dist /etc/sems/etc/api_call_trigger.conf
```

Nếu hiện tại chỉ có `/etc/sems/etc/api_layer.conf`, cần đồng bộ nội dung thủ công.

### Điều kiện 3: queue directory tồn tại

```bash
sudo mkdir -p /var/spool/sems/api_queue
sudo chmod 755 /var/spool/sems/api_queue
```

### Điều kiện 4: Python runtime files đủ bộ

Hiện tại thư mục cài đặt là:

```bash
ls -la /usr/local/lib/sems/apps/api_call_trigger/
```

Tối thiểu nên thấy:

- `api_server.py`
- `config.py`
- `models.py`
- `queue_manager.py`
- `utils.py`
- `__init__.py`

Ngoài ra, do `api_server.py` import `logging_config.py`, file đó cũng cần có mặt ở runtime. Hiện tại đây là một mismatch cần lưu ý.

## Chuẩn bị softphone

## Linphone

### Cài đặt

```bash
sudo apt update
sudo apt install linphone
```

Hoặc dùng bản desktop/mobile chính thức.

### Tạo account đúng cách

**Không tạo account trên SEMS.**

Bạn tạo extension trên SIP registrar/PBX, ví dụ:

- SIP Server/PBX: `192.168.1.10`
- Username: `1001`
- Password: `123456`
- Domain: `192.168.1.10`

Trong Linphone nhập:

```text
Username: 1001
Password: 123456
Domain: 192.168.1.10
Transport: UDP
```

Kỳ vọng:

- trạng thái account là `Registered`
- có thể nhận cuộc gọi từ PBX

## Zoiper

Thiết lập tương tự:

- Username: `1001`
- Password: `123456`
- Domain/Host: `192.168.1.10`
- Outbound proxy: nếu PBX yêu cầu

## Cấu hình SEMS đúng để test

## 1. Build

```bash
cd /home/huy/Documents/vns/sems
mkdir -p build && cd build
cmake -DSEMS_USE_PYTHON=ON ..
make -j$(nproc)
sudo make install
```

## 2. Nội dung `api_call_trigger.conf` kỳ vọng

File:

```text
/etc/sems/etc/api_call_trigger.conf
```

Nội dung tối thiểu nên là:

```ini
[api]
api_port = 8080
auth_enabled = true
auth_token = your_secret_token_here
queue_path = /var/spool/sems/api_queue
```

Lưu ý:

- hiện template source trong repo là `etc/api_layer.conf`
- nhưng runtime bạn nên dùng tên `api_call_trigger.conf`
- nếu chưa có file live config, copy từ `.dist`

## 3. Nội dung `sems.conf` kỳ vọng

Trong `/etc/sems/sems.conf`, các dòng quan trọng tối thiểu nên là:

```ini
plugin_path=/usr/local/lib/sems/plug-in/
plugin_config_path=/etc/sems/etc/

load_plugins=wav;gsm;ilbc;api_call_trigger
application=api_call_trigger

fork=no
stderr=yes
loglevel=3
```

### Không nên giữ block cũ như sau

```ini
load_plugins=wav;isac;l16;speex;g722;gsm;ilbc;webconference
```

Vì:

- `webconference` không phải app bạn đang test
- `g722` có thể làm SEMS fail nếu `g722.so` không tồn tại

## 4. Cách chạy đúng

Lệnh đúng để chạy foreground:

```bash
sems -f /etc/sems/sems.conf -E
```

Không dùng:

```bash
sems -f
```

vì `-f` bắt buộc phải có path config file.

## Quy trình test theo từng mức

## Mức 1: sanity test hiện tại

Đây là mức bạn test được ngay cả khi hệ thống chưa sẵn sàng gọi SIP thật.

### Test Python-side

```bash
cd /home/huy/Documents/vns/sems
python3 test_basic_functionality.py
python3 demo_api_functionality.py
```

Kỳ vọng:

- config load được
- validate số điện thoại chạy đúng
- queue manager enqueue/mark processed chạy đúng
- model serialize/deserialize đúng

## Mức 2: kiểm tra deploy artifacts

```bash
ls -la /usr/local/lib/sems/apps/api_call_trigger/
ls -la /usr/local/lib/sems/plug-in/
ls -la /etc/sems/etc/api_call_trigger.conf.dist
ls -la /etc/sems/etc/api_call_trigger.conf
ls -la /var/spool/sems/api_queue
```

Chỉ khi các file và thư mục này hợp lệ mới nên thử gọi SIP thật.

## Mức 3: test softphone registration

### Trên PBX/registrar

Tạo extension ví dụ:

- extension: `1001`
- password: `123456`

### Trên softphone

Đăng ký account `1001` vào PBX.

Kỳ vọng:

- trạng thái `Registered`
- từ một máy khác trong cùng SIP system gọi `1001` được

Nếu bước này chưa pass, SEMS cũng không thể gọi đến softphone ổn định.

## Mức 4: test HTTP API

Nếu API server thực sự đang chạy ở `:8080`:

```bash
curl http://localhost:8080/health
curl http://localhost:8080/metrics
```

Test trigger:

```bash
curl -X POST http://localhost:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination": "sip:1001@192.168.1.10"}'
```

Hoặc nếu app hỗ trợ gọi qua number routing trong SIP infrastructure của bạn:

```bash
curl -X POST http://localhost:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination": "+841234567890"}'
```

Kỳ vọng:

- trả HTTP `202`
- có `request_id`
- request được đưa vào queue

## Mức 5: test gọi SIP end-to-end

Kỳ vọng đầy đủ khi hệ thống hoàn chỉnh:

1. Gửi HTTP request thành công
2. Request xuất hiện trong queue
3. SEMS xử lý request và phát SIP INVITE outbound
4. PBX route đến softphone `1001`
5. Softphone đổ chuông
6. Nhấc máy
7. Hệ thống phát IVR/audio
8. Call state và log được cập nhật

## Checklist sẵn sàng gọi

Đánh dấu từng mục trước khi thử gọi thật:

- [ ] `api_call_trigger.so` tồn tại trong `/usr/local/lib/sems/plug-in/`
- [ ] `/etc/sems/etc/api_call_trigger.conf` tồn tại
- [ ] `queue_path` trong config trỏ đến `/var/spool/sems/api_queue`
- [ ] `/var/spool/sems/api_queue` đã được tạo
- [ ] softphone đã `Registered` vào SIP registrar/PBX
- [ ] `load_plugins` không còn `g722` nếu plugin đó không tồn tại
- [ ] `load_plugins` có `api_call_trigger`
- [ ] `application=api_call_trigger`
- [ ] `sems -f /etc/sems/sems.conf -E` khởi động không lỗi
- [ ] port `5060` hoặc port SIP tương ứng đang listen
- [ ] port `8080` đang listen nếu API server được chạy trong mode runtime bạn đang dùng

## Troubleshooting

## 1. SEMS không khởi động

Kiểm tra:

```bash
sems -f /etc/sems/sems.conf -E
```

Các lỗi thường gặp:

- `missing argument for option '-f'`
  - bạn chạy sai lệnh, phải thêm path config

- `cannot open shared object file` với `g722.so`
  - `load_plugins` đang gọi plugin không tồn tại

- `application not found`
  - chưa có `api_call_trigger.so` trong `plugin_path`

## 2. Softphone không nhận được cuộc gọi

Kiểm tra:

1. softphone có thật sự `Registered` trên PBX không
2. đích gọi có phải là SIP URI/PBX route hợp lệ không
3. PBX có route cuộc gọi đến extension không
4. NAT/firewall có chặn SIP/RTP không

## 3. API không phản hồi

Kiểm tra:

```bash
ss -tulpn | grep -E ':5060|:8080'
```

Nếu không có listener `:8080`, API server chưa chạy.

## 4. Queue không hoạt động

Kiểm tra:

```bash
ls -la /var/spool/sems/api_queue
```

Nếu thư mục không tồn tại, tạo lại và cập nhật `queue_path` trong config.

## Kết luận

### Kết luận theo trạng thái hiện tại

Tại thời điểm cập nhật tài liệu này, hệ thống đã test thành công theo hướng:

- API nhận request
- queue file được tạo
- SEMS đọc queue
- SEMS gọi ra Asterisk
- Asterisk trả `180 Ringing` và `200 OK`
- file audio mặc định được load và gắn vào phiên outbound
- khi phát xong, cuộc gọi tự kết thúc bằng `BYE`

### Điều cần nhớ khi test thật

- **softphone account vẫn phải tạo trên SIP registrar/PBX** như Asterisk
- **SEMS không được dùng như registrar mặc định trong mô hình này**
- đích gọi đúng là extension trên PBX, ví dụ:

```text
sip:1001@10.12.20.182:5060
```

### Hành vi hiện tại của app

Ứng dụng `api_call_trigger` hiện đang hoạt động theo kiểu:

1. gọi outbound tới softphone qua Asterisk
2. khi đầu bên kia nghe máy
3. phát file audio mặc định
4. phát xong thì tự cúp máy

Nếu muốn menu IVR, DTMF, hoặc giữ máy lâu hơn sau khi phát xong, đó là bước mở rộng tiếp theo chứ không còn là lỗi deploy/runtime.
