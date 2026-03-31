# Requirements: Hệ thống Thông báo Tư vấn Gói cước

**Defined:** 2026-03-31
**Core Value:** Khách hàng nhận được thông báo tư vấn gói cước một cách tự động và chuyên nghiệp thông qua cuộc gọi điện thoại, giúp tăng tỷ lệ chuyển đổi và giảm chi phí vận hành so với gọi thủ công.

## v1 Requirements

### API Integration

- [ ] **API-01**: Hệ thống có REST API endpoint để trigger cuộc gọi
- [ ] **API-02**: API nhận tham số endpoint đích (số điện thoại SIP)
- [ ] **API-03**: API trả về trạng thái request (accepted/rejected)
- [ ] **API-04**: API hỗ trợ authentication cơ bản

### Call Management

- [x] **CALL-01**: Hệ thống có thể thực hiện cuộc gọi đến bất kỳ endpoint SIP nào
- [x] **CALL-02**: Xử lý các trạng thái cuộc gọi (thành công/thất bại/bận/không nghe máy)
- [x] **CALL-03**: Hỗ trợ timeout và retry logic cơ bản
- [x] **CALL-04**: Logging đầy đủ thông tin cuộc gọi

### IVR Playback

- [ ] **IVR-01**: Hệ thống có thể phát file audio IVR từ thư mục local
- [ ] **IVR-02**: Hỗ trợ định dạng WAV và MP3 cho file audio
- [ ] **IVR-03**: Có cơ chế fallback nếu file audio không tồn tại
- [ ] **IVR-04**: Cấu hình đường dẫn file audio qua config

### SEMS Integration

- [x] **SEMS-01**: Tích hợp với SEMS core để xử lý media
- [ ] **SEMS-02**: Sử dụng module ivr hoặc dsm của SEMS cho logic IVR
- [x] **SEMS-03**: Cấu hình app_mapping cho ứng dụng custom
- [x] **SEMS-04**: Xử lý lỗi khi SEMS không khả dụng

### Monitoring

- [ ] **MON-01**: Logging cơ bản cho debugging và monitoring
- [ ] **MON-02**: Theo dõi số lượng cuộc gọi thành công/thất bại
- [ ] **MON-03**: Health check endpoint cho hệ thống

## v2 Requirements

### Database Integration

- **DB-01**: Lấy nội dung IVR từ database thay vì file static
- **DB-02**: Hỗ trợ dynamic content generation dựa trên profile khách hàng
- **DB-03**: Caching mechanism cho nội dung database

### Advanced Features

- **ADV-01**: Web dashboard để quản lý campaigns
- **ADV-02**: Reporting và analytics cơ bản
- **ADV-03**: Schedule campaigns theo thời gian

## Out of Scope

| Feature | Reason |
|---------|--------|
| Multi-language support | Complexity for v1, will add in v2 |
| Voice recognition/AI analysis | Out of scope for notification system |
| Mobile app integration | Focus on core calling functionality first |
| Real-time call monitoring | Advanced feature for future versions |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| API-01 | Phase 1 | Pending |
| API-02 | Phase 1 | Pending |
| API-03 | Phase 1 | Pending |
| API-04 | Phase 1 | Pending |
| CALL-01 | Phase 2 | In Progress |
| CALL-02 | Phase 2 | In Progress |
| CALL-03 | Phase 2 | In Progress |
| CALL-04 | Phase 2 | In Progress |
| IVR-01 | Phase 3 | In Progress |
| IVR-02 | Phase 3 | In Progress |
| IVR-03 | Phase 3 | In Progress |
| IVR-04 | Phase 3 | In Progress |
| SEMS-01 | Phase 2 | In Progress |
| SEMS-02 | Phase 3 | In Progress |
| SEMS-03 | Phase 2 | In Progress |
| SEMS-04 | Phase 2 | In Progress |
| MON-01 | Phase 4 | Pending |
| MON-02 | Phase 4 | Pending |
| MON-03 | Phase 4 | Pending |

**Coverage:**
- v1 requirements: 19 total
- Mapped to phases: 19
- Unmapped: 0 ✓

---
*Requirements defined: 2026-03-31*
*Last updated: 2026-03-31 after initial definition*