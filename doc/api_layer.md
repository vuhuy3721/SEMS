# API Layer Documentation

## Overview

The API Layer provides a RESTful HTTP interface to trigger automated phone calls through SEMS. This enables external systems to initiate call notifications for package counseling, announcements, or any other voice-based communication.

## Installation

### Build Requirements
- Python 3.x development headers
- Flask web framework
- SEMS built with Python support enabled

### Build Instructions
```bash
# Enable Python modules when configuring SEMS
cmake -DSEMS_USE_PYTHON=ON ..

# Build SEMS
make

# Install SEMS (includes API layer)
sudo make install
```

### Configuration

The API layer configuration is located at `/etc/sems/etc/api_layer.conf`:

```ini
[api]
# API server port
api_port = 8080

# Enable/disable authentication
auth_enabled = true

# Authentication token (used with Bearer auth)
auth_token = your_secret_token_here

# Queue directory path for storing call requests
queue_path = /var/spool/sems/api_queue
```

## API Endpoints

### POST /api/v1/call

Trigger a phone call to the specified destination.

**Request Headers:**
- `Content-Type: application/json`
- `Authorization: Bearer <token>` (required if auth_enabled=true)

**Request Body:**
```json
{
  "destination": "+1234567890"
}
```

**Phone Number Format:**
- International format preferred: `+1234567890`
- Minimum 10 digits, maximum 15 digits
- Optional `+` prefix
- Only digits allowed (no spaces, dashes, parentheses)

**Response Codes:**
- `202 Accepted`: Call request queued successfully
- `400 Bad Request`: Invalid JSON, missing destination, or invalid phone number
- `401 Unauthorized`: Missing or invalid authentication token
- `405 Method Not Allowed`: Non-POST request to this endpoint
- `500 Internal Server Error`: Queue system failure

**Success Response:**
```json
{
  "status": "queued",
  "request_id": "a1b2c3d4-e5f6-7890-g1h2-i3j4k5l6m7n8",
  "message": "Call request queued successfully"
}
```

### GET /health

Health check endpoint for monitoring.

**Response:**
```json
{
  "status": "healthy"
}
```

## Usage Examples

### Trigger a call with curl (with authentication):
```bash
curl -X POST http://localhost:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer your_secret_token_here" \
  -d '{"destination": "+1234567890"}'
```

### Trigger a call with curl (without authentication):
```bash
# First disable auth in api_layer.conf: auth_enabled = false
curl -X POST http://localhost:8080/api/v1/call \
  -H "Content-Type: application/json" \
  -d '{"destination": "+1234567890"}'
```

### Health check:
```bash
curl http://localhost:8080/health
```

## Integration with SEMS Core

The API layer stores validated call requests as JSON files in the queue directory (`/var/spool/sems/api_queue` by default). SEMS core components can monitor this directory and process the queued requests to initiate actual SIP calls.

Each queue file contains:
- `destination`: Phone number to call
- `request_id`: Unique identifier for tracking
- `timestamp`: ISO timestamp of request
- `status`: Current status (pending/processing/completed)

## Error Handling

The API layer includes comprehensive error handling:

- **Authentication errors**: Return 401 with clear error message
- **Validation errors**: Return 400 with specific validation failure
- **Queue errors**: Return 500 if file system operations fail
- **Logging**: All errors are logged with appropriate severity

## Testing

Run the test suite with pytest:
```bash
cd /path/to/sems
pytest apps/api_layer/tests/
```

## Security Considerations

- Always enable authentication in production environments
- Use strong, unique authentication tokens
- Restrict API access via firewall rules if possible
- Monitor API usage and implement rate limiting if needed
- Ensure the queue directory has appropriate permissions

## Troubleshooting

### Common Issues:

1. **"Module not found" errors**: Ensure SEMS was built with `-DSEMS_USE_PYTHON=ON`
2. **Authentication failures**: Verify the `auth_token` in config matches your request
3. **Queue directory permission errors**: Ensure SEMS process has write access to the queue directory
4. **Port binding errors**: Check if another service is using the configured API port

### Log Locations:
- API layer logs: Standard SEMS logging (stderr or log files based on SEMS configuration)
- Queue operation logs: Included in standard SEMS logs

## Future Enhancements

- Database-backed queuing system
- Webhook callbacks for call status updates
- Advanced phone number validation with libphonenumber
- Rate limiting and IP blocking
- Multi-tenant support with API keys
- Real-time call status API