# Phase 02: SEMS Integration - Research

## Objective
Research how to implement Phase 2: SEMS Integration - Tích hợp với SEMS core và thiết lập cơ chế gọi điện.

## Context
Based on the phase context and requirements, we need to integrate with SEMS core to:
- Establish mechanism for initiating outbound SIP calls based on queued requests from the API layer
- Process queued call requests from Phase 1
- Initiate SIP calls to destination endpoints
- Handle call state reporting (success/failure/busy)
- Proper logging

## Requirements to Address
- CALL-01: System can make calls to any SIP endpoint
- CALL-02: Handle call states (success/failure/busy/no answer)
- CALL-03: Support basic timeout and retry logic
- CALL-04: Comprehensive call logging
- SEMS-01: Integrate with SEMS core for media handling
- SEMS-03: Configure app_mapping for custom application
- SEMS-04: Handle errors when SEMS is unavailable

## Technical Approach

### 1. SEMS Application Module Creation
- Create a new SEMS application module called `api_call_trigger`
- Follow the factory pattern with `AmSessionFactory`
- Integrate via `apps/CMakeLists.txt` when built with `-DSEMS_USE_PYTHON=ON`

### 2. Queue Processing Mechanism
- Use file system polling to monitor queue directory for new requests
- Queue files are JSON format from Phase 1 with destination, request_id, timestamp, status
- Process queue files by reading JSON, extracting destination, and initiating outbound call
- Mark processed queue files with `.processed` extension to prevent reprocessing

### 3. Call Initiation Pattern
- Use `AmB2BCallerSession` base class to initiate outbound calls from queued requests
- Use `connectCallee()` method to initiate the actual outbound SIP call to destination number
- Follow patterns from `apps/click2dial/Click2Dial.cpp` for outbound call initiation

### 4. Call State Management
- Monitor call states (ringing, answered, busy, failed, no answer) and log appropriately
- Implement timeout handling for calls that don't connect within a reasonable time (default 30 seconds)
- Implement retry logic for temporary failures with exponential backoff (max 3 attempts)

### 5. Error Handling
- Graceful handling of malformed queue files (log error and mark as processed)
- Handle SIP connection failures and report back to logging system
- Handle errors when SEMS is unavailable

## Integration Points

### Core Classes to Use
- `AmB2BCallerSession`: Core class for initiating outbound calls, provides `connectCallee()` method
- `AmSipDialog`: SIP dialog management for outbound calls
- `AmSessionFactory`: Factory pattern for creating session instances

### File Locations
- Queue directory: `./sems_api_queue` (default from Phase 1)
- Configuration: `etc/api_call_trigger.conf` (new config file)
- Log files: Standard SEMS logging mechanism using `DBG()`, `INFO()`, `WARN()`, `ERROR()` macros

## Implementation Strategy

### Step 1: Queue Monitor
- Create a daemon that polls the queue directory at regular intervals (1-2 seconds)
- Identify unprocessed queue files (JSON format from Phase 1)
- Parse the JSON to extract destination information

### Step 2: Call Session Creation
- Create an instance of our custom SEMS application module
- Use `AmB2BCallerSession` to initiate outbound calls
- Pass destination information to the call initiation method

### Step 3: Call State Tracking
- Implement callbacks to track call state changes
- Log states: dialing, ringing, answered, busy, failed, no answer
- Implement timeout logic (30 seconds default)

### Step 4: Result Reporting
- Update queue file or create result file indicating call outcome
- Log comprehensive call information with timestamps, endpoint, status, duration
- Mark original queue file as processed

## Potential Challenges and Solutions

### Challenge 1: Race Conditions in Queue Processing
- **Solution**: Atomic file operations (rename to .processing then .processed) to prevent multiple processes from handling the same request

### Challenge 2: SEMS Resource Management
- **Solution**: Implement proper session cleanup and memory management for high-volume scenarios

### Challenge 3: Error Recovery
- **Solution**: Robust retry logic with exponential backoff and proper error classification

## References
- `core/AmB2BSession.h` — B2B session management, `connectCallee()` method for outbound calls
- `apps/click2dial/Click2Dial.cpp` — Example implementation of outbound call initiation using `AmB2BCallerSession`
- `apps/api_layer/queue_manager.py` — Queue file format and structure (Phase 1 output)

## Validation Architecture
- Unit tests for queue processing logic
- Integration tests for SIP call initiation
- Mock SEMS environment for testing call states
- End-to-end test from API request to completed call