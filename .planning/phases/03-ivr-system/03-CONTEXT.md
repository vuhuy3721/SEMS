# Phase 3: IVR System - Context

**Gathered:** 2026-03-31
**Status:** Ready for planning

<domain>
## Phase Boundary

Implement IVR (Interactive Voice Response) system that plays audio files during calls. Integrate with the API Call Trigger module to play audio IVR content (WAV/MP3) when calls are connected. Provide flexible configuration for audio file paths and implement fallback mechanisms when files are missing.

</domain>

<decisions>
## Implementation Decisions

### IVR playback mechanism
- **D-01:** Use SEMS built-in audio file playback capabilities (AmAudioFile) to play WAV/MP3 files during calls
- **D-02:** Integrate with the API Call Trigger module from Phase 2 to initiate IVR playback after call connection
- **D-03:** Support both WAV and MP3 audio formats to accommodate various file types

### Configuration system
- **D-04:** Create configuration file (etc/ivr_system.conf) to specify default audio file paths
- **D-05:** Allow dynamic audio file specification via API request parameters (extend Phase 1 API to accept audio file name)
- **D-06:** Implement fallback mechanism - if specified audio file doesn't exist, fall back to default greeting

### Integration approach
- **D-07:** Extend the API Call Trigger application to support IVR playback after call establishment
- **D-08:** Use the existing queue mechanism from Phase 1 to pass IVR file information along with destination
- **D-09:** Leverage SEMS' IVR module capabilities or create custom IVR session handler

### Error handling
- **D-10:** Handle missing audio files gracefully with fallback to default message
- **D-11:** Log audio playback failures and statistics
- **D-12:** Implement timeout handling for IVR playback to prevent indefinite loops

### the agent's Discretion
- Specific audio file format conversion utilities if needed
- Exact timeout values for IVR playback
- Detailed fallback message content
- Memory management for audio file buffering

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### IVR implementation
- `core/AmAudioFile.h` — Audio file playback capabilities for WAV/MP3 support
- `apps/click2dial/Click2Dial.cpp` — Example of audio file usage in SEMS applications
- `apps/api_call_trigger` — API Call Trigger module from Phase 2 (integration point)

### Configuration
- `etc/api_layer.conf` — API layer configuration example (Phase 1 output)
- `etc/api_call_trigger.conf` — Call trigger configuration (Phase 2 output)

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `AmAudioFile`: Core class for audio file playback with support for multiple formats
- `AmB2BCallerSession`: Base class from Phase 2 API Call Trigger that can be extended for IVR functionality
- File-based queue system from Phase 1 with JSON format for request parameters
- Configuration system using AmConfigReader pattern

### Established Patterns
- SEMS application modules follow factory pattern with AmSessionFactory
- Configuration via .conf files loaded at startup
- Logging using SEMS DBG(), INFO(), WARN(), ERROR() macros
- Audio file handling following click2dial example

### Integration Points
- IVR system will extend API Call Trigger module functionality
- Queue files can be extended to include IVR file path parameter
- Audio playback follows same patterns as click2dial application

</code_context>

<specifics>
## Specific Ideas

- The IVR system should be flexible enough to support different audio greetings based on time of day or caller
- Integration should be seamless with the existing API layer and queue mechanism
- Audio files should be easily configurable and swappable without code changes
- The system should maintain good audio quality during playback

</specifics>

<deferred>
## Deferred Ideas

- Dynamic audio generation from text-to-speech (Phase 4)  
- Advanced IVR menu systems with DTMF input - future enhancement
- Real-time audio streaming - future enhancement
- Multiple language support - future enhancement

</deferred>

---

*Phase: 03-ivr-system*
*Context gathered: 2026-03-31*