"""
Utility functions for API layer
"""

import re
from uuid import uuid4


def validate_phone_number(phone):
    """
    Validate phone number format
    
    Args:
        phone (str): Phone number to validate
        
    Returns:
        bool: True if valid, False otherwise
    """
    if not phone:
        return False
    # Basic regex for international phone numbers: optional +, 10-15 digits
    pattern = r'^[+]?[0-9]{10,15}$'
    return bool(re.match(pattern, phone))


def generate_request_id():
    """
    Generate unique request ID
    
    Returns:
        str: Unique request ID
    """
    return str(uuid4())