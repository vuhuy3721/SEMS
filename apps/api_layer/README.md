# API Layer Module

## Quick Start

The API Layer module provides a RESTful HTTP interface to trigger phone calls through SEMS.

### Prerequisites
- SEMS built with Python support (`-DSEMS_USE_PYTHON=ON`)
- Flask Python package installed

### Configuration
Copy the sample configuration file:
```bash
sudo cp etc/api_layer.conf /etc/sems/etc/
```

Edit `/etc/sems/etc/api_layer.conf` to set your authentication token and other options.

### Starting the API Server
The API server starts automatically when SEMS is started with the API layer enabled.

### Testing
Test the health endpoint:
```bash
curl http://localhost:8080/health
```

Trigger a test call (replace `your_token` with your actual auth token):
```bash
curl -X POST http://localhost:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_token" \
  -d '{"destination": "+1234567890"}'
```

## Configuration Options

| Option | Default | Description |
|--------|---------|-------------|
| `api_port` | 8080 | Port for the API server |
| `auth_enabled` | true | Enable/disable authentication |
| `auth_token` | secret_token | Authentication token for Bearer auth |
| `queue_path` | /var/spool/sems/api_queue | Directory for storing queued call requests |

## Integration Notes

- The API layer depends on the Flask web framework
- Call requests are stored as JSON files in the queue directory
- SEMS core components should monitor the queue directory to process requests
- The module follows SEMS Python coding conventions and error handling patterns

## Testing

Run unit tests:
```bash
pytest apps/api_layer/tests/
```

## Dependencies

- Python 3.x
- Flask
- Standard library modules: json, os, pathlib, uuid, datetime, logging, configparser