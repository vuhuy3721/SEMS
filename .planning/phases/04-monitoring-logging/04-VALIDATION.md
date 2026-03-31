---
phase: 4
slug: monitoring-logging
status: draft
nyquist_compliant: false
wave_0_complete: false
created: 2026-03-31
---

# Phase 4 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | pytest 7.x |
| **Config file** | tests/conftest.py |
| **Quick run command** | `pytest tests/test_monitoring.py -x` |
| **Full suite command** | `pytest tests/ -k "monitoring or logging" --tb=short` |
| **Estimated runtime** | ~45 seconds |

---

## Sampling Rate

- **After every task commit:** Run `pytest tests/test_monitoring.py -x`
- **After every plan wave:** Run `pytest tests/ -k "monitoring or logging" --tb=short`
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** 60 seconds

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|-----------|-------------------|-------------|--------|
| 04-01-01 | 01 | 1 | MON-01 | integration | `pytest tests/test_logging.py::test_structured_logging` | ✅ / ❌ W0 | ⬜ pending |
| 04-02-01 | 02 | 1 | MON-02 | unit | `pytest tests/test_metrics.py::test_call_statistics` | ✅ / ❌ W0 | ⬜ pending |
| 04-03-01 | 03 | 2 | MON-03 | integration | `pytest tests/test_health.py::test_health_endpoint` | ✅ / ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `tests/test_monitoring.py` — stubs for MON-01, MON-02, MON-03
- [ ] `tests/conftest.py` — shared fixtures for monitoring components
- [ ] `tests/helpers.py` — helper functions for testing SEMS integration

*If none: "Existing infrastructure covers all phase requirements."*

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Real SEMS health check | MON-03 | Requires live SEMS instance | Start SEMS, trigger call, verify health endpoint shows correct status |
| Call statistics accuracy | MON-02 | Requires actual call data | Make several test calls with different outcomes, verify metrics endpoint shows correct counts |

*If none: "All phase behaviors have automated verification."*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 60s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending