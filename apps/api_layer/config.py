"""
Configuration management for API layer
"""

import os
from configparser import ConfigParser


class Config:
    """Configuration class for API layer"""
    
    def __init__(self, config_file=None):
        self.config_file = config_file or '/etc/sems/api_layer.conf'
        self.parser = ConfigParser()
        self._load_config()
    
    def _load_config(self):
        """Load configuration from file"""
        if os.path.exists(self.config_file):
            self.parser.read(self.config_file)
        else:
            # Use defaults if config file doesn't exist
            self._set_defaults()
    
    def _set_defaults(self):
        """Set default configuration values"""
        if not self.parser.has_section('api'):
            self.parser.add_section('api')
        self.parser.set('api', 'api_port', '8080')
        self.parser.set('api', 'auth_enabled', 'true')
        self.parser.set('api', 'auth_token', 'secret_token')
        self.parser.set('api', 'queue_path', '/var/spool/sems/api_queue')
    
    @property
    def api_port(self):
        """Get API port"""
        return int(self.parser.get('api', 'api_port', fallback='8080'))
    
    @property
    def auth_enabled(self):
        """Check if authentication is enabled"""
        return self.parser.getboolean('api', 'auth_enabled', fallback=True)
    
    @property
    def auth_token(self):
        """Get authentication token"""
        return self.parser.get('api', 'auth_token', fallback='secret_token')
    
    @property
    def queue_path(self):
        """Get queue path"""
        return self.parser.get('api', 'queue_path', fallback='/var/spool/sems/api_queue')


def load_config(config_file=None):
    """Load configuration and return Config instance"""
    return Config(config_file)