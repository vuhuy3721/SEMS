"""
Queue manager for API layer - handles request queuing and storage
"""

import os
import json
import logging
from pathlib import Path
from datetime import datetime

from .models import CallRequest
from .utils import generate_request_id

# Set up logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)


class QueueManager:
    """Manages queuing of call requests for SEMS processing"""
    
    def __init__(self, queue_path=None):
        """
        Initialize queue manager
        
        Args:
            queue_path (str): Path to queue directory
        """
        self.queue_path = queue_path or '/var/spool/sems/api_queue'
        self._ensure_queue_directory()
    
    def _ensure_queue_directory(self):
        """Ensure queue directory exists"""
        try:
            Path(self.queue_path).mkdir(parents=True, exist_ok=True)
        except Exception as e:
            logger.error(f"Failed to create queue directory {self.queue_path}: {e}")
            raise
    
    def enqueue_call_request(self, destination, auth_info=None):
        """
        Enqueue a call request
        
        Args:
            destination (str): Phone number to call
            auth_info (dict): Optional authentication info
            
        Returns:
            tuple: (success: bool, request_id: str)
        """
        try:
            # Generate unique request ID
            request_id = generate_request_id()
            
            # Create call request
            call_request = CallRequest(
                destination=destination,
                request_id=request_id,
                timestamp=datetime.utcnow().isoformat(),
                status='pending'
            )
            
            # Create queue file path
            queue_file = os.path.join(self.queue_path, f"{request_id}.json")
            
            # Write to queue file atomically
            temp_file = f"{queue_file}.tmp"
            try:
                with open(temp_file, 'w') as f:
                    f.write(call_request.to_json())
                # Atomic rename
                os.rename(temp_file, queue_file)
                logger.info(f"Queued call request {request_id} for {destination}")
                return True, request_id
            except Exception as e:
                # Clean up temp file if it exists
                if os.path.exists(temp_file):
                    os.remove(temp_file)
                logger.error(f"Failed to write queue file {queue_file}: {e}")
                return False, None
                
        except Exception as e:
            logger.error(f"Failed to enqueue call request: {e}")
            return False, None
    
    def get_pending_requests(self):
        """
        Get all pending call requests
        
        Returns:
            list: List of CallRequest objects
        """
        pending_requests = []
        try:
            if not os.path.exists(self.queue_path):
                return pending_requests
                
            for filename in os.listdir(self.queue_path):
                if filename.endswith('.json') and not filename.endswith('.processed'):
                    filepath = os.path.join(self.queue_path, filename)
                    try:
                        with open(filepath, 'r') as f:
                            data = json.load(f)
                            call_request = CallRequest.from_dict(data)
                            pending_requests.append(call_request)
                    except Exception as e:
                        logger.error(f"Failed to read queue file {filepath}: {e}")
                        continue
        except Exception as e:
            logger.error(f"Failed to get pending requests: {e}")
            
        return pending_requests
    
    def mark_processed(self, request_id):
        """
        Mark a request as processed
        
        Args:
            request_id (str): Request ID to mark as processed
            
        Returns:
            bool: True if successful, False otherwise
        """
        try:
            queue_file = os.path.join(self.queue_path, f"{request_id}.json")
            processed_file = f"{queue_file}.processed"
            
            if os.path.exists(queue_file):
                os.rename(queue_file, processed_file)
                logger.info(f"Marked request {request_id} as processed")
                return True
            else:
                logger.warning(f"Queue file not found for request {request_id}")
                return False
                
        except Exception as e:
            logger.error(f"Failed to mark request {request_id} as processed: {e}")
            return False


def enqueue_call_request(destination, auth_info=None, queue_path=None):
    """
    Convenience function to enqueue a call request
    
    Args:
        destination (str): Phone number to call
        auth_info (dict): Optional authentication info
        queue_path (str): Optional queue path override
        
    Returns:
        tuple: (success: bool, request_id: str)
    """
    queue_manager = QueueManager(queue_path)
    return queue_manager.enqueue_call_request(destination, auth_info)