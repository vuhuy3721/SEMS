# Phase 3 Research: IVR System Implementation

## Objective
Research how to implement Phase 3: IVR System - Deploy IVR content playback from audio files

Answer: "What do I need to know to PLAN this phase well?"

## Phase Description
Triển khai hệ thống phát nội dung IVR từ file audio

**Goal:** Triển khai hệ thống phát nội dung IVR từ file audio
**Requirements:** IVR-01, IVR-02, IVR-03, IVR-04, SEMS-02
**Success criteria:**
1. When a call is connected, the system automatically plays IVR audio file from configured directory
2. Supports both WAV and MP3 audio formats for audio files
3. If audio file does not exist, the system has fallback mechanism (play default message or log error)
4. Audio file paths can be configured in config file without recompilation

## Research Focus Areas

### 1. SEMS Audio File Capabilities
Understanding how SEMS handles audio file playback and IVR functionality

- SEMS has built-in audio file handling through `AmAudioFile` class
- Supports WAV and MP3 formats via underlying audio libraries
- Audio files are loaded and played during call sessions
- Audio playback is typically handled in session loops using AmAudioFile instances

### 2. Audio File Integration Patterns
How audio files are used in existing SEMS applications

- The `click2dial` application provides a good example of audio file usage
- Audio files are instantiated as AmAudioFile objects
- Audio playback typically happens in the session's onRTPPacketReceived or similar callback methods
- Need to understand how to properly manage audio file lifecycle and resources

### 3. IVR Implementation Approaches
Different ways to implement IVR functionality in SEMS

- Custom IVR application module extending basic SEMS application patterns
- Integration with existing call trigger mechanisms
- Audio file queuing and playback scheduling
- Handling of audio file format conversions if needed

### 4. Configuration Management
How to handle audio file paths and IVR settings

- SEMS uses configuration files in .conf format
- Configuration is typically loaded via AmConfigReader or similar mechanisms
- Audio file paths should be configurable without code changes
- Fallback mechanisms for missing audio files

## Technical Approach Analysis

### Option 1: Extend API Call Trigger Module
- Build upon the existing API Call Trigger module from Phase 2
- Add IVR playback functionality after call establishment
- Leverage existing queue mechanism to pass audio file information
- Pros: Reuses existing code, maintains consistency
- Cons: May require significant refactoring of existing module

### Option 2: Create Dedicated IVR Application Module
- Build a standalone IVR application module
- Separate concerns from call triggering functionality
- Cleaner architecture but duplicates some queue handling logic
- Pros: Better separation of concerns, easier to maintain
- Cons: More code duplication with existing modules

### Option 3: Hybrid Approach
- Extend the API Call Trigger but with clear separation
- Create reusable IVR components that can be used by other modules
- Maintain existing functionality while adding IVR capabilities
- Pros: Balanced approach, promotes code reuse
- Cons: More complex implementation

## Recommended Approach: Hybrid Approach (Option 3)

Based on the context decisions (D-07, D-08), the hybrid approach aligns well with the requirement to "Extend the API Call Trigger application to support IVR playback after call establishment" while using "the existing queue mechanism from Phase 1 to pass IVR file information along with destination".

### Implementation Architecture

1. **IVR Session Handler**
   - Extend AmB2BCallerSession to create IVR-enabled call sessions
   - Implement audio file playback after call connection
   - Handle fallback mechanisms for missing files

2. **Configuration System**
   - Create etc/ivr_system.conf for audio file paths
   - Support dynamic file specification via API parameters
   - Implement fallback configuration for default messages

3. **Queue Integration**
   - Extend existing JSON queue format to include IVR file paths
   - Pass audio file information from API to call sessions
   - Maintain backward compatibility with existing queue structure

## Audio File Format Support

### WAV Support
- Native support in SEMS through AmAudioFile
- No additional dependencies required
- Higher quality but larger file sizes
- Recommended for critical IVR prompts

### MP3 Support
- Requires appropriate codecs linked with SEMS
- Smaller file sizes, good for longer messages
- Potential licensing considerations for commercial use
- May require additional codec libraries

## Error Handling and Fallback Mechanisms

### File Not Found Handling
- Check for audio file existence before attempting playback
- Implement graceful fallback to default message
- Log file access errors for troubleshooting

### Playback Failure Recovery
- Handle corrupted audio files
- Manage resource cleanup after failed playback
- Prevent infinite retry loops

## Integration with Existing Infrastructure

### API Layer Extension
- Extend Phase 1 API to accept audio file parameters
- Maintain existing call trigger functionality
- Add IVR-specific endpoints if needed

### Queue Processing Enhancement
- Modify queue processor to handle IVR file information
- Maintain backward compatibility with existing queue items
- Add validation for audio file paths

## Validation Architecture

### Dimension 8: Implementation Validation
- Audio file playback functionality works correctly
- Both WAV and MP3 formats supported as specified
- Fallback mechanism activates when files are missing
- Configuration system allows path changes without recompilation
- Integration with existing modules maintains stability

## Potential Pitfalls and Mitigations

### Audio Resource Management
- Risk: Memory leaks from improperly managed audio file resources
- Mitigation: Proper cleanup in session destruction methods

### File System Dependencies
- Risk: System relies heavily on file system accessibility
- Mitigation: Implement proper error handling and fallback mechanisms

### Performance Considerations
- Risk: Audio file loading impacting call setup time
- Mitigation: Stream audio files rather than loading entirely into memory

## Dependencies and Requirements

### Required SEMS Components
- AmAudioFile for audio playback
- AmB2BCallerSession as base class for IVR sessions
- AmConfigReader for configuration management
- Core SEMS event loop for timing

### External Dependencies
- For MP3 support: appropriate codec libraries
- File system access for audio files
- Audio hardware drivers for playback

## Next Steps for Planning

1. Define specific tasks for IVR session implementation
2. Plan configuration file structure and loading
3. Design queue format extensions for IVR parameters
4. Create error handling and fallback implementation tasks
5. Plan integration testing for audio playback functionality