# IVR System Integration Guide

## Overview
The IVR (Interactive Voice Response) system enables automated audio playback during SIP calls initiated through the API Call Trigger module. This system is designed to play audio files when calls are connected, supporting both WAV and MP3 formats.

## Architecture

### Components
- **IVRHandler**: Core component responsible for audio file playback
- **ApiCallTrigger**: Modified to integrate IVR functionality
- **CallQueueProcessor**: Extended to handle IVR parameters in queue files
- **Configuration**: `etc/ivr_system.conf` for system-wide settings

### Flow
1. API request triggers a call with optional IVR audio file specification
2. Queue file is created with call parameters including audio file path
3. ApiCallTrigger picks up the queue file and extracts IVR parameters
4. When call connects, IVRHandler plays the specified audio file
5. Fallback mechanism activates if specified file doesn't exist

## Configuration

### IVR System Configuration (`etc/ivr_system.conf`)
```ini
# Default audio file path - used when no specific file is requested
default_audio_file = ./audio/default_ivr_greeting.wav

# Directory where IVR audio files are stored
audio_path = ./audio/

# Fallback audio file - used if default_audio_file is also missing
fallback_audio_file = ./audio/fallback_message.wav

# Maximum time to wait for audio playback (seconds)
max_playback_duration = 60

# Whether to log audio file access attempts
log_audio_access = true

# Audio file format preferences (wav, mp3)
audio_format_order = wav,mp3
```

### API Call Trigger Configuration (`etc/api_call_trigger.conf`)
The IVR system integrates with existing API Call Trigger configuration.

## API Usage

### Queue File Format
```json
{
  "destination": "1234567890",
  "ivr_audio_file": "./audio/promo_message.wav",
  "timestamp": "2025-01-01T12:00:00Z",
  "request_type": "ivr_call"
}
```

Alternative format:
```json
{
  "destination": "1234567890",
  "audio_file": "./audio/promo_message.mp3"
}
```

### Python Script Usage
Use the provided script to create IVR-enabled call requests:

```bash
python3 scripts/create_ivr_call.py +1234567890 ./audio/welcome_message.wav
```

## Audio File Support

### Formats
- **WAV**: Native support through SEMS' AmAudioFile
- **MP3**: Support depends on MP3 build configuration

### File Location
Audio files should be placed in the configured audio path or use absolute paths.

## Fallback Mechanism
If a specified audio file doesn't exist:
1. The system attempts to play the default audio file
2. If default also doesn't exist, the fallback audio file is used
3. If all files are missing, the call proceeds without IVR

## Queue Processing
- IVR-enabled calls are processed alongside regular calls
- Queue files with IVR parameters are identified by the presence of `ivr_audio_file` or `audio_file` fields
- Backward compatibility is maintained for existing queue files

## Troubleshooting

### Common Issues
- **Audio file not playing**: Check file existence and permissions
- **Wrong audio format**: Verify file format is supported (WAV/MP3)
- **Queue file ignored**: Confirm JSON format is valid and required fields are present

### Logging
IVR events are logged with the `ivr_handler` module identifier for easy tracking.

## Security Considerations
- Validate audio file paths to prevent directory traversal
- Ensure audio files come from trusted sources
- Monitor queue directory for unauthorized file creation