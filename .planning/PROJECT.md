# Hệ thống Thông báo Tư vấn Gói cước sử dụng SEMS

## What This Is

Hệ thống tự động thực hiện cuộc gọi đến khách hàng để tư vấn về các gói cước dịch vụ thông qua API HTTP/REST. Hệ thống sử dụng SEMS (SIP Express Media Server) làm nền tảng media server, cho phép trigger cuộc gọi động đến bất kỳ endpoint nào được cung cấp qua API, sau đó phát nội dung IVR từ file audio có sẵn hoặc từ database.

## Core Value

Khách hàng nhận được thông báo tư vấn gói cước một cách tự động và chuyên nghiệp thông qua cuộc gọi điện thoại, giúp tăng tỷ lệ chuyển đổi và giảm chi phí vận hành so với gọi thủ công.

## Requirements

### Validated

- ✓ API Layer with HTTP/REST interface - completed in Phase 1
- ✓ SEMS Integration with API Call Trigger module - completed in Phase 2  
- ✓ IVR System with audio playback capabilities - completed in Phase 3
- ✓ Monitoring & Logging with structured logs and health checks - completed in Phase 4

### Active

- [ ] Hệ thống có thể nhận request HTTP/REST để trigger cuộc gọi
- [ ] Endpoint đích (số điện thoại) được xác định động qua API
- [ ] Hệ thống có thể phát file audio IVR có sẵn
- [ ] Hỗ trợ mở rộng để lấy nội dung IVR từ database trong tương lai
- [ ] Tích hợp với SEMS để xử lý cuộc gọi SIP và media
- [ ] Xử lý trạng thái cuộc gọi (thành công/thất bại/bận)

### Out of Scope

- Giao diện web quản trị - sẽ được xây dựng trong giai đoạn sau
- Hỗ trợ đa ngôn ngữ - sẽ được thêm vào phiên bản v2
- Tích hợp AI để phân tích phản hồi giọng nói - out of scope cho v1

## Context

- SEMS đã được cài đặt và build thành công trong môi trường development
- Môi trường hỗ trợ các module cần thiết: jsonrpc, xmlrpc2di, ivr
- Hệ thống cần tương thích với hạ tầng VoIP hiện có
- File audio IVR sẽ được chuẩn bị trước ở định dạng WAV/MP3

## Constraints

- **Tech stack**: SEMS C++ core, Python modules cho IVR logic, REST API layer
- **Timeline**: MVP cần hoàn thành trong 4-6 tuần
- **Compatibility**: Phải hoạt động với SIP infrastructure hiện tại
- **Performance**: Hỗ trợ ít nhất 50 cuộc gọi đồng thời
- **Security**: API phải có authentication cơ bản

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Sử dụng REST API thay vì XML-RPC | Dễ tích hợp hơn với hệ thống hiện đại | — Pending |
| File audio tĩnh cho v1, database cho v2 | Giảm độ phức tạp ban đầu, dễ triển khai nhanh | — Pending |

---
*Last updated: 2026-03-31 after Phase 4 completion*