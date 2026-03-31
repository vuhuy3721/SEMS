"""
REST API server for SEMS notification system
"""

from flask import Flask, request, jsonify
import re
import logging

from .config import load_config
from .queue_manager import enqueue_call_request

# Initialize Flask app
app = Flask(__name__)

# Load configuration
config = load_config()

# Set up logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)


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
    try:
        # Validate authentication
        if config.auth_enabled and not validate_auth():
            return jsonify({'error': 'Unauthorized'}), 401
        
        # Parse JSON payload
        if not request.is_json:
            return jsonify({'error': 'Content-Type must be application/json'}), 400
        
        data = request.get_json()
        if not data:
            return jsonify({'error': 'Invalid JSON'}), 400
        
        destination = data.get('destination')
        if not destination:
            return jsonify({'error': 'Missing destination field'}), 400
        
        # Validate phone number
        if not validate_phone_number(destination):
            return jsonify({'error': 'Invalid phone number format'}), 400
        
        # Enqueue the call request
        success, request_id = enqueue_call_request(
            destination=destination,
            queue_path=config.queue_path
        )
        
        if success:
            return jsonify({
                'status': 'queued',
                'request_id': request_id,
                'message': 'Call request queued successfully'
            }), 202
        else:
            logger.error(f"Failed to queue call request for {destination}")
            return jsonify({
                'error': 'Queue error',
                'message': 'Failed to queue call request'
            }), 500
        
    except Exception as e:
        logger.error(f"Error processing call request: {e}")
        return jsonify({'error': 'Internal server error'}), 500


@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({'status': 'healthy'}), 200


@app.errorhandler(405)
def method_not_allowed(e):
    """Handle method not allowed errors"""
    return jsonify({'error': 'Method not allowed'}), 405


if __name__ == '__main__':
    app.run(host='0.0.0.0', port=config.api_port, debug=False)