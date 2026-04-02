"""
Logging configuration for API layer
Implements structured JSON logging for easier parsing and analysis
"""

import logging
import json
import sys
from datetime import datetime


class StructuredFormatter(logging.Formatter):
    """Custom formatter that creates JSON structured logs"""
    
    def format(self, record):
        log_entry = {
            'timestamp': datetime.utcnow().strftime('%Y-%m-%d %H:%M:%S.%f')[:-3],
            'level': record.levelname,
            'logger': record.name,
            'module': record.module,
            'severity': record.levelname,
            'message': record.getMessage()
        }
        
        # Add any extra fields that were passed
        if hasattr(record, '__dict__'):
            for key, value in record.__dict__.items():
                if key not in ['name', 'msg', 'args', 'levelname', 'levelno', 'pathname', 
                              'filename', 'module', 'lineno', 'funcName', 'created', 
                              'msecs', 'relativeCreated', 'thread', 'threadName', 
                              'processName', 'process', 'getMessage']:
                    log_entry[key] = value
        
        return json.dumps(log_entry)


def setup_structured_logging():
    """Set up structured logging for the API layer"""
    
    # Create logger
    logger = logging.getLogger()
    logger.setLevel(logging.INFO)
    
    # Create console handler
    handler = logging.StreamHandler(sys.stdout)
    handler.setLevel(logging.INFO)
    
    # Create structured formatter
    formatter = StructuredFormatter()
    
    handler.setFormatter(formatter)
    logger.addHandler(handler)
    
    # Prevent duplicate logs from Flask's default logger
    logging.getLogger('werkzeug').setLevel(logging.ERROR)
    
    return logger


def log_api_request(endpoint, method, request_body, response_code, processing_time):
    """Log API request with structured format"""
    logger = logging.getLogger(__name__)
    
    log_data = {
        'event_type': 'api_request',
        'endpoint': endpoint,
        'method': method,
        'response_code': response_code,
        'processing_time_ms': processing_time,
        'component': 'api_layer'
    }
    
    # Add request body if it's not too large (truncate if needed)
    if len(str(request_body)) <= 1000:  # Limit to 1000 chars
        log_data['request_body'] = str(request_body)
    else:
        log_data['request_body_truncated'] = str(request_body)[:1000] + '...'
    
    logger.info('API request processed', extra=log_data)


def log_call_attempt(call_id, destination, status, duration=0, error_code=None):
    """Log call attempt with structured format"""
    logger = logging.getLogger(__name__)
    
    log_data = {
        'event_type': 'call_attempt',
        'call_id': call_id,
        'destination': destination,
        'status': status,
        'duration_seconds': duration,
        'component': 'api_layer'
    }
    
    if error_code:
        log_data['error_code'] = error_code
    
    logger.info('Call attempt processed', extra=log_data)


def log_ivr_playback(call_id, audio_file, status, duration=0):
    """Log IVR playback event with structured format"""
    logger = logging.getLogger(__name__)
    
    log_data = {
        'event_type': 'ivr_playback',
        'call_id': call_id,
        'audio_file': audio_file,
        'status': status,
        'duration_seconds': duration,
        'component': 'ivr_system'
    }
    
    logger.info('IVR playback processed', extra=log_data)


def log_system_event(component, level, message, **kwargs):
    """Log a general system event with structured format"""
    logger = logging.getLogger(__name__)
    
    log_data = {
        'event_type': 'system_event',
        'component': component,
        'level': level.upper(),
        'message': message
    }
    
    # Add any additional context fields
    log_data.update(kwargs)
    
    if level.lower() == 'error':
        logger.error(message, extra=log_data)
    elif level.lower() == 'warning' or level.lower() == 'warn':
        logger.warning(message, extra=log_data)
    elif level.lower() == 'debug':
        logger.debug(message, extra=log_data)
    else:
        logger.info(message, extra=log_data)