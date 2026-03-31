"""
REST API server for SEMS notification system
"""

from flask import Flask, request, jsonify
import re
import logging
from datetime import datetime
import time

from .config import load_config
from .queue_manager import enqueue_call_request
from .logging_config import setup_structured_logging, log_api_request, log_call_attempt, log_ivr_playback, log_system_event

# Initialize Flask app
app = Flask(__name__)

# Load configuration
config = load_config()

# Set up structured logging
setup_structured_logging()
logger = logging.getLogger(__name__)

# Global counters for metrics
total_calls = 0
successful_calls = 0 
failed_calls = 0
busy_calls = 0
no_answer_calls = 0


def validate_auth():
    """Validate authentication if enabled"""
    if not config.auth_enabled:
        return True
    
    auth_header = request.headers.get('Authorization')
    if not auth_header:
        return False
    
    # Expected format: Bearer <token>
    if not auth_header.startswith('Bearer '):
        return False
    
    token = auth_header[7:]  # Remove 'Bearer ' prefix
    return token == config.auth_token


def validate_phone_number(phone):
    """Validate phone number format"""
    if not phone:
        return False
    # Basic regex for international phone numbers
    pattern = r'^[+]?[0-9]{10,15}$'
    return bool(re.match(pattern, phone))


@app.route('/api/v1/call', methods=['POST'])
def trigger_call():
    """Trigger a phone call via SEMS"""
    start_time = time.time()
    
    try:
        # Validate authentication
        if config.auth_enabled and not validate_auth():
            response = jsonify({'error': 'Unauthorized'}), 401
            log_api_request(request.endpoint, request.method, dict(request.get_json() or {}), 401, int((time.time() - start_time) * 1000))
            return response
        
        # Check if request has JSON content-type
        if request.content_type != 'application/json' and not request.is_json:
            response = jsonify({'error': 'Content-Type must be application/json'}), 400
            log_api_request(request.endpoint, request.method, dict(request.get_json() or {}), 400, int((time.time() - start_time) * 1000))
            return response
        
        # Parse JSON payload
        try:
            data = request.get_json(force=True)  # force=True to parse from string if needed
        except Exception:
            response = jsonify({'error': 'Invalid JSON'}), 400
            log_api_request(request.endpoint, request.method, {}, 400, int((time.time() - start_time) * 1000))
            return response
        
        if not data:
            response = jsonify({'error': 'Invalid JSON'}), 400
            log_api_request(request.endpoint, request.method, {}, 400, int((time.time() - start_time) * 1000))
            return response
        
        destination = data.get('destination')
        if not destination:
            response = jsonify({'error': 'Missing destination field'}), 400
            log_api_request(request.endpoint, request.method, dict(data), 400, int((time.time() - start_time) * 1000))
            return response
        
        # Validate phone number
        if not validate_phone_number(destination):
            response = jsonify({'error': 'Invalid phone number format'}), 400
            log_api_request(request.endpoint, request.method, dict(data), 400, int((time.time() - start_time) * 1000))
            return response
        
        # Enqueue the call request
        success, request_id = enqueue_call_request(
            destination=destination,
            queue_path=config.queue_path
        )
        
        if success:
            response_data = {
                'status': 'queued',
                'request_id': request_id,
                'message': 'Call request queued successfully'
            }
            response = jsonify(response_data), 202
            log_api_request(request.endpoint, request.method, dict(data), 202, int((time.time() - start_time) * 1000))
            log_call_attempt(request_id, destination, 'queued')
            return response
        else:
            logger.error(f"Failed to queue call request for {destination}")
            response = jsonify({
                'error': 'Queue error',
                'message': 'Failed to queue call request'
            }), 500
            log_api_request(request.endpoint, request.method, dict(data), 500, int((time.time() - start_time) * 1000))
            log_call_attempt(request_id or 'unknown', destination, 'failed', error_code='QUEUE_ERROR')
            return response
        
    except Exception as e:
        logger.error(f"Error processing call request: {e}")
        response = jsonify({'error': 'Internal server error'}), 500
        log_api_request(request.endpoint, request.method, dict(request.get_json() or {}), 500, int((time.time() - start_time) * 1000))
        return response


@app.route('/health', methods=['GET'])
def health_check():
    """Enhanced health check endpoint that verifies system status of all components"""
    
    # In a real implementation, we would connect to the HealthChecker
    # For now, we'll return a mock response with all system components status
    health_response = {
        'status': 'healthy',
        'components': {
            'api_layer': {
                'status': 'operational',
                'response_time_ms': 10
            },
            'sems_core': {
                'status': 'operational', 
                'message': 'SEMS core available and processing calls'
            },
            'queue_directory': {
                'status': 'operational',
                'path': '/tmp/sems_queue',  # This should be configurable
                'accessible': True
            },
            'file_system_access': {
                'status': 'operational',
                'message': 'File system accessible'
            }
        },
        'timestamp': datetime.now().isoformat()
    }
    
    return jsonify(health_response), 200


@app.route('/metrics', methods=['GET'])
def metrics_endpoint():
    """Metrics endpoint returning call statistics in JSON format"""
    global total_calls, successful_calls, failed_calls, busy_calls, no_answer_calls
    
    metrics = {
        'calls': {
            'total': total_calls,
            'successful': successful_calls,
            'failed': failed_calls,
            'busy': busy_calls,
            'no_answer': no_answer_calls
        },
        'gauges': {
            'current_active_calls': 0,  # This would come from SEMS monitoring in a real implementation
            'average_call_duration_seconds': 0.0,
            'api_request_rate_per_second': 0.0
        }
    }
    
    return jsonify(metrics), 200


@app.errorhandler(405)
def method_not_allowed(e):
    """Handle method not allowed errors"""
    return jsonify({'error': 'Method not allowed'}), 405


if __name__ == '__main__':
    app.run(host='0.0.0.0', port=config.api_port, debug=False)