# Phase 2: SEMS Integration - Context

**Gathered:** 2026-03-31
**Status:** Ready for planning

<domain>
## Phase Boundary

Integrate with SEMS core and establish mechanism for initiating outbound SIP calls based on queued requests from the API layer. Process queued call requests from Phase 1, initiate SIP calls to destination endpoints, handle call state reporting (success/failure/busy), and proper logging.

</domain>

<decisions>
## Implementation Decisions

### Call initiation mechanism
- **D-01:** Use `AmB2BCallerSession` base class to initiate outbound calls from queued requests
- **D-02:** Implement a queue processing daemon that monitors the queue directory (`./sems_api_queue` by default) and creates outbound calls for each queued request
- **D-03:** Use `connectCallee()` method to initiate the actual outbound SIP call to the destination number

### Call state handling
- **D-04:** Monitor call states (ringing, answered, busy, failed, no answer) and log appropriately
- **D-05:** Implement timeout handling for calls that don't connect within a reasonable time (default 30 seconds)
- **D-06:** Mark processed queue files with `.processed` extension to prevent reprocessing

### Integration approach
- **D-07:** Create a new SEMS application module called `api_call_trigger` that processes queued requests
- **D-08:** Use file system polling mechanism to monitor queue directory for new requests
- **D-09:** Process queue files by reading the JSON, extracting the destination, and initiating an outbound call

### Error handling
- **D-10:** Graceful handling of malformed queue files (log error and mark as processed)
- **D-11:** Handle SIP connection failures and report back to logging system
- **D-12:** Implement retry logic for temporary failures with exponential backoff (max 3 attempts)

### the agent's Discretion
- Specific polling interval timing (default 1-2 seconds)
- Exact timeout values for different call states
- Detailed error message formatting
- Memory management for queue processing

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Call processing
- `core/AmB2BSession.h` — B2B session management, `connectCallee()` method for outbound calls
- `apps/click2dial/Click2Dial.cpp` — Example implementation of outbound call initiation using `AmB2BCallerSession`

### Queue processing
- `apps/api_layer/queue_manager.py` — Queue file format and structure (Phase 1 output)
- `etc/api_layer.conf` — Default queue path configuration

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `AmB2BCallerSession`: Core class for initiating outbound calls, provides `connectCallee()` method
- `AmSipDialog`: SIP dialog management for outbound calls
- File-based queue system from Phase 1: JSON files with destination, request_id, timestamp, status

### Established Patterns
- SEMS application modules follow factory pattern with `AmSessionFactory`
- Configuration via `.conf` files loaded at startup
- Logging using SEMS `DBG()`, `INFO()`, `WARN()`, `ERROR()` macros

### Integration Points
- New module will integrate via `apps/CMakeLists.txt` when built with `-DSEMS_USE_PYTHON=ON`
- Queue directory monitoring connects to API layer queue files
- SIP call initiation follows same patterns as `click2dial` and `sbc` modules

</code_context>

<specifics>
## Specific Ideas

- The queue processing should be efficient and not block other operations
- Call status updates should be logged for monitoring purposes
- The system should handle high volume gracefully with proper resource management
- Follow the same authentication and security patterns as other SEMS modules

</specifics>

<deferred>
## Deferred Ideas

- Real-time status updates back to API callers - Phase 4
- Advanced call routing algorithms - future enhancement
- Call recording functionality - future enhancement

</deferred>

---

*Phase: 02-sems-integration*
*Context gathered: 2026-03-31*