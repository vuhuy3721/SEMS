# api_call_trigger

`api_call_trigger` is a SEMS application module plus a small Python HTTP API.

It provides this flow:

1. HTTP client sends `POST /api/v1/call`
2. Python API validates the destination and writes a queue file
3. SEMS module watches the queue directory
4. SEMS creates an outbound SIP call
5. When the remote side answers, SEMS plays a WAV file
6. After playback finishes, the call is terminated

## Runtime components

### SEMS plug-in

- Installed to: `/usr/local/lib/sems/plug-in/api_call_trigger.so`
- Loaded by `sems.conf` through:

```ini
load_plugins=wav;gsm;ilbc;api_call_trigger
application=api_call_trigger
```

### Python API server

- Installed to: `/usr/local/lib/sems/apps/api_call_trigger/`
- Started separately with:

```bash
export PYTHONPATH=/usr/local/lib/sems/apps
python3 -m api_call_trigger.api_server
```

Or with the helper script in this repo:

```bash
bash runtime/run-live-api-server.sh
```

## Config files

### `/etc/sems/etc/api_call_trigger.conf`

Main queue and HTTP config:

```ini
queue_directory=/var/spool/sems/api_queue
queue_path=/var/spool/sems/api_queue
poll_interval_ms=1000
call_timeout_sec=30
max_retry_attempts=3
api_port=8080
auth_enabled=true
auth_token=your_secret_token_here
```

### `/etc/sems/etc/ivr_system.conf`

Playback config:

```ini
default_audio_file=/usr/local/lib/sems/audio/default_en.wav
audio_path=/usr/local/lib/sems/audio/
fallback_audio_file=/usr/local/lib/sems/audio/default_en.wav
```

By default the module plays `default_en.wav`, which already exists in a normal SEMS install.

## API usage

### Health check

```bash
curl http://127.0.0.1:8080/health
```

### Trigger a call to SIP URI

```bash
curl -X POST http://127.0.0.1:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination":"sip:1001@10.12.20.182:5060"}'
```

### Trigger a call to phone number

```bash
curl -X POST http://127.0.0.1:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination":"+841234567890"}'
```

## Deployment notes

- SEMS itself is **not** used here as a registrar for softphones
- The practical setup is:
  - Asterisk or another SIP registrar/PBX registers the softphone
  - SEMS calls the SIP extension on that PBX
- Example destination:
  - `sip:1001@10.12.20.182:5060`

## Testing

Run Python-side tests:

```bash
python3 -m pytest apps/api_call_trigger/tests/ -q
```

For full deployment and Android softphone testing, see:

- `HUONG-DAN-DEPLOY.md`
- `HUONG-DAN-TEST.md`
