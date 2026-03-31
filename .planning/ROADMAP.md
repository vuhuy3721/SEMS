# Roadmap: Hệ thống Thông báo Tư vấn Gói cước

**Created:** 2026-03-31
**Phases:** 4
**Requirements mapped:** 19/19 ✓

## Phase Structure

| # | Phase | Goal | Requirements | Success Criteria |
|---|-------|------|--------------|------------------|
| 1 | API Layer | Xây dựng REST API layer để nhận request trigger cuộc gọi | API-01, API-02, API-03, API-04 | 1. Có thể gửi HTTP request để trigger cuộc gọi<br>2. API xác thực request hợp lệ<br>3. Trả về response status chính xác |
| 2 | SEMS Integration | Tích hợp với SEMS core và thiết lập cơ chế gọi điện | CALL-01, CALL-02, CALL-03, CALL-04, SEMS-01, SEMS-03, SEMS-04 | 1. SEMS có thể nhận lệnh từ API layer<br>2. Thực hiện cuộc gọi đến endpoint bất kỳ<br>3. Xử lý các trạng thái cuộc gọi cơ bản<br>4. Logging đầy đủ thông tin cuộc gọi |
| 3 | IVR System | Triển khai hệ thống phát nội dung IVR từ file audio | IVR-01, IVR-02, IVR-03, IVR-04, SEMS-02 | 1. Phát được file audio WAV/MP3 qua cuộc gọi<br>2. Cấu hình đường dẫn file linh hoạt<br>3. Cơ chế fallback khi file không tồn tại<br>4. Tích hợp với SEMS IVR module |
| 4 | Monitoring & Logging | Triển khai hệ thống monitoring và logging đầy đủ | MON-01, MON-02, MON-03 | 1. Logging chi tiết cho debugging<br>2. Thống kê cuộc gọi thành công/thất bại<br>3. Health check endpoint hoạt động |

---

## Phase Details

### Phase 1: API Layer ✓ COMPLETE
**Goal:** Xây dựng REST API layer để nhận request trigger cuộc gọi
**Requirements:** API-01, API-02, API-03, API-04
**Success criteria:**
1. Có thể gửi HTTP POST request đến `/api/v1/call` với JSON payload chứa số điện thoại đích
2. API xác thực request hợp lệ (format số điện thoại, authentication)
3. Trả về HTTP response với status code và message phù hợp
4. Request hợp lệ được queue để xử lý bởi hệ thống SEMS

**Plans:** 3 plans ✓ COMPLETE

Plans:
- [x] 01-01-PLAN.md — Create REST API server with Flask
- [x] 01-02-PLAN.md — Implement request queuing mechanism  
- [x] 01-03-PLAN.md — Create tests and documentation

**UI hint:** no

### Phase 2: SEMS Integration  
**Goal:** Tích hợp với SEMS core và thiết lập cơ chế gọi điện
**Requirements:** CALL-01, CALL-02, CALL-03, CALL-04, SEMS-01, SEMS-03, SEMS-04
**Success criteria:**
1. SEMS có thể nhận lệnh từ API layer thông qua cơ chế IPC hoặc file-based communication
2. Hệ thống có thể thực hiện cuộc gọi SIP đến bất kỳ endpoint nào được cung cấp
3. Xử lý các trạng thái cuộc gọi: thành công, thất bại, bận, không nghe máy
4. Logging đầy đủ thông tin cuộc gọi bao gồm timestamp, endpoint, status, duration

**Plans:** 3 plans

Plans:
- [x] 02-01-PLAN.md — Create API Call Trigger application module
- [x] 02-02-PLAN.md — Implement call state handling and logging
- [x] 02-03-PLAN.md — Add error handling and configuration

**UI hint:** no

### Phase 3: IVR System
**Goal:** Triển khai hệ thống phát nội dung IVR từ file audio
**Requirements:** IVR-01, IVR-02, IVR-03, IVR-04, SEMS-02
**Success criteria:**
1. Khi cuộc gọi được kết nối, hệ thống tự động phát file audio IVR từ thư mục cấu hình
2. Hỗ trợ cả định dạng WAV và MP3 cho file audio
3. Nếu file audio không tồn tại, hệ thống có cơ chế fallback (phát message mặc định hoặc log error)
4. Đường dẫn file audio có thể được cấu hình trong file config mà không cần recompile

**Plans:** 4 plans

Plans:
- [x] 03-01-PLAN.md — Create IVR handler component with audio playback capabilities
- [x] 03-02-PLAN.md — Integrate IVR functionality with API Call Trigger module
- [x] 03-03-PLAN.md — Extend API and queue system for IVR parameters
- [x] 03-04-PLAN.md — Verify IVR functionality and create documentation

**UI hint:** no

### Phase 4: Monitoring & Logging ✓ COMPLETE
**Goal:** Triển khai hệ thống monitoring và logging đầy đủ
**Requirements:** MON-01, MON-02, MON-03
**Success criteria:**
1. Hệ thống ghi log chi tiết cho tất cả các hoạt động (API calls, call attempts, IVR playback)
2. Có endpoint `/metrics` trả về thống kê cuộc gọi (total, success, failed, busy)
3. Có health check endpoint `/health` trả về trạng thái hệ thống (SEMS status, API status, file system access)

**Plans:** 3 plans ✓ COMPLETE

Plans:
- [x] 04-01-PLAN.md — Implement comprehensive structured logging for all system components
- [x] 04-02-PLAN.md — Implement metrics collection and /metrics endpoint  
- [x] 04-03-PLAN.md — Implement health check endpoint with comprehensive system checks

**UI hint:** no