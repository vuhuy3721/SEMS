"""
Unit tests for API server
"""

import pytest
import json
from unittest.mock import patch, mock_open

from apps.api_call_trigger.api_server import app, validate_phone_number


@pytest.fixture
def client():
    """Create test client"""
    app.config['TESTING'] = True
    from apps.api_call_trigger.api_server import config

    original_auth = config.auth_enabled
    config.auth_enabled = False
    try:
        yield app.test_client()
    finally:
        config.auth_enabled = original_auth


def test_health_check(client):
    """Test health check endpoint"""
    response = client.get('/health')
    assert response.status_code == 200
    data = json.loads(response.data)
    assert data['status'] == 'healthy'


def test_trigger_call_valid_request(client):
    """Test trigger call with valid request"""
    # Mock the enqueue_call_request function to avoid file system operations
    with patch('apps.api_call_trigger.api_server.enqueue_call_request') as mock_enqueue:
        mock_enqueue.return_value = (True, 'test-request-id')
        
        response = client.post(
            '/api/v1/call',
            json={'destination': '+1234567890'},
            headers={'Authorization': 'Bearer secret_token'}
        )
        
        assert response.status_code == 202
        data = json.loads(response.data)
        assert data['status'] == 'queued'
        assert data['request_id'] == 'test-request-id'


def test_trigger_call_valid_sip_uri(client):
    """Test trigger call with valid SIP URI destination"""
    with patch('apps.api_call_trigger.api_server.enqueue_call_request') as mock_enqueue:
        mock_enqueue.return_value = (True, 'sip-request-id')

        response = client.post(
            '/api/v1/call',
            json={'destination': 'sip:1001@192.168.1.10:5060'},
            headers={'Authorization': 'Bearer secret_token'}
        )

        assert response.status_code == 202
        data = json.loads(response.data)
        assert data['status'] == 'queued'
        assert data['request_id'] == 'sip-request-id'


def test_trigger_call_invalid_phone(client):
    """Test trigger call with invalid phone number"""
    response = client.post(
        '/api/v1/call',
        json={'destination': 'invalid-phone'},
        headers={'Authorization': 'Bearer secret_token'}
    )
    
    assert response.status_code == 400
    data = json.loads(response.data)
    assert 'error' in data


def test_trigger_call_missing_auth(client):
    """Test trigger call without authentication"""
    # Temporarily enable auth for this test
    from apps.api_call_trigger.api_server import config
    original_auth = config.auth_enabled
    config.auth_enabled = True
    
    try:
        response = client.post(
            '/api/v1/call',
            json={'destination': '+1234567890'}
        )
        
        assert response.status_code == 401
        data = json.loads(response.data)
        assert 'error' in data
    finally:
        config.auth_enabled = original_auth


def test_trigger_call_invalid_json(client):
    """Test trigger call with invalid JSON"""
    response = client.post(
        '/api/v1/call',
        data='invalid json',
        content_type='application/json',
        headers={'Authorization': 'Bearer secret_token'}
    )
    
    assert response.status_code == 400
    data = json.loads(response.data)
    assert 'error' in data


def test_trigger_call_missing_destination(client):
    """Test trigger call with missing destination"""
    response = client.post(
        '/api/v1/call',
        json={},
        headers={'Authorization': 'Bearer secret_token'}
    )
    
    assert response.status_code == 400
    data = json.loads(response.data)
    assert 'error' in data


def test_method_not_allowed(client):
    """Test method not allowed"""
    response = client.get('/api/v1/call')
    assert response.status_code == 405
    data = json.loads(response.data)
    assert 'error' in data


def test_validate_phone_number():
    """Test phone number validation"""
    # Valid phone numbers
    assert validate_phone_number('+1234567890')
    assert validate_phone_number('1234567890')
    assert validate_phone_number('+123456789012345')  # 15 digits max
    assert validate_phone_number('12345678901')  # 11 digits
    assert validate_phone_number('sip:1001@192.168.1.10')
    assert validate_phone_number('sip:1001@192.168.1.10:5060')
    assert validate_phone_number('sip:testuser@pbx.local')
    
    # Invalid phone numbers
    assert not validate_phone_number('')
    assert not validate_phone_number('invalid')
    assert not validate_phone_number('+123')  # too short
    assert not validate_phone_number('+1234567890123456')  # too long
    assert not validate_phone_number('123-456-7890')  # contains non-digits
    assert not validate_phone_number('sip:1001')
    assert not validate_phone_number('sip:@192.168.1.10')
