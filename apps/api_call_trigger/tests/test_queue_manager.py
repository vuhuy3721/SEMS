"""
Unit tests for queue manager
"""

import pytest
import json
import os
import tempfile
from unittest.mock import patch, mock_open

from apps.api_call_trigger.queue_manager import QueueManager, enqueue_call_request
from apps.api_call_trigger.models import CallRequest


def test_call_request_serialization():
    """Test CallRequest serialization"""
    request = CallRequest(destination='+1234567890')
    json_str = request.to_json()
    parsed_request = CallRequest.from_json(json_str)
    
    assert parsed_request.destination == '+1234567890'
    assert parsed_request.request_id == request.request_id
    assert parsed_request.status == 'pending'


def test_queue_manager_enqueue():
    """Test queue manager enqueue functionality"""
    with tempfile.TemporaryDirectory() as temp_dir:
        queue_manager = QueueManager(queue_path=temp_dir)
        
        success, request_id = queue_manager.enqueue_call_request('+1234567890')
        
        assert success is True
        assert request_id is not None
        
        # Check that file was created
        queue_file = os.path.join(temp_dir, f"{request_id}.json")
        assert os.path.exists(queue_file)
        
        # Check file contents
        with open(queue_file, 'r') as f:
            data = json.load(f)
            assert data['destination'] == '+1234567890'
            assert data['request_id'] == request_id
            assert data['status'] == 'pending'


def test_queue_manager_get_pending():
    """Test getting pending requests"""
    with tempfile.TemporaryDirectory() as temp_dir:
        queue_manager = QueueManager(queue_path=temp_dir)
        
        # Enqueue a request
        success, request_id = queue_manager.enqueue_call_request('+1234567890')
        assert success is True
        
        # Get pending requests
        pending = queue_manager.get_pending_requests()
        assert len(pending) == 1
        assert pending[0].destination == '+1234567890'
        assert pending[0].request_id == request_id


def test_queue_manager_mark_processed():
    """Test marking requests as processed"""
    with tempfile.TemporaryDirectory() as temp_dir:
        queue_manager = QueueManager(queue_path=temp_dir)
        
        # Enqueue a request
        success, request_id = queue_manager.enqueue_call_request('+1234567890')
        assert success is True
        
        # Mark as processed
        result = queue_manager.mark_processed(request_id)
        assert result is True
        
        # Check that original file is gone and processed file exists
        original_file = os.path.join(temp_dir, f"{request_id}.json")
        processed_file = os.path.join(temp_dir, f"{request_id}.json.processed")
        
        assert not os.path.exists(original_file)
        assert os.path.exists(processed_file)


def test_enqueue_call_request_function():
    """Test the convenience enqueue function"""
    with tempfile.TemporaryDirectory() as temp_dir:
        success, request_id = enqueue_call_request(
            '+1234567890', 
            queue_path=temp_dir
        )
        
        assert success is True
        assert request_id is not None
        
        # Check that file was created
        queue_file = os.path.join(temp_dir, f"{request_id}.json")
        assert os.path.exists(queue_file)


def test_queue_manager_error_handling():
    """Test queue manager error handling"""
    # Test with invalid queue path
    with pytest.raises(Exception):
        queue_manager = QueueManager(queue_path='/nonexistent/path/that/cannot/be/created')