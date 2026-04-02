"""Utility functions for API layer."""

import re
from uuid import uuid4


def validate_destination(destination):
    """Validate outbound destination.

    Supports either:
    - E.164 / numeric phone numbers: +1234567890, 1234567890
    - SIP URIs: sip:1001@pbx.local, sip:1001@192.168.1.10:5060
    """
    if not destination:
        return False

    phone_pattern = r'^[+]?[0-9]{10,15}$'
    sip_uri_pattern = r'^sip:[^@\s]+@[^@\s:;>]+(?::[0-9]{1,5})?(?:;[^\s]+)?$'

    return bool(re.match(phone_pattern, destination) or re.match(sip_uri_pattern, destination))


def validate_phone_number(phone):
    """Backward-compatible alias for destination validation."""
    return validate_destination(phone)


def generate_request_id():
    """
    Generate unique request ID
    
    Returns:
        str: Unique request ID
    """
    return str(uuid4())
