"""
Data models for API layer
"""

import json
from datetime import datetime
from uuid import uuid4


class CallRequest:
    """Represents a call request from the API"""
    
    def __init__(self, destination, request_id=None, timestamp=None, status='pending'):
        self.destination = destination
        self.request_id = request_id or str(uuid4())
        self.timestamp = timestamp or datetime.utcnow().isoformat()
        self.status = status
    
    def to_dict(self):
        """Convert to dictionary for JSON serialization"""
        return {
            'destination': self.destination,
            'request_id': self.request_id,
            'timestamp': self.timestamp,
            'status': self.status
        }
    
    @classmethod
    def from_dict(cls, data):
        """Create instance from dictionary"""
        return cls(
            destination=data['destination'],
            request_id=data.get('request_id'),
            timestamp=data.get('timestamp'),
            status=data.get('status', 'pending')
        )
    
    def to_json(self):
        """Convert to JSON string"""
        return json.dumps(self.to_dict())
    
    @classmethod
    def from_json(cls, json_str):
        """Create instance from JSON string"""
        data = json.loads(json_str)
        return cls.from_dict(data)