"""Configuration management for the api_call_trigger runtime."""

import os
from configparser import ConfigParser


class Config:
    """Configuration class for API layer and SEMS module settings."""
    
    def __init__(self, config_file=None):
        self.config_file = config_file or '/etc/sems/etc/api_call_trigger.conf'
        self.parser = ConfigParser()
        self._load_config()
        # Store the auth state separately to allow mutation during tests
        self._auth_enabled = self.parser.getboolean('api', 'auth_enabled', fallback=True)
    
    def _load_config(self):
        """Load configuration from file"""
        candidate_files = [self.config_file]

        # Transitional fallback for older installs that still create api_layer.conf.
        legacy_path = '/etc/sems/etc/api_layer.conf'
        if self.config_file != legacy_path:
            candidate_files.append(legacy_path)

        for candidate in candidate_files:
            if not os.path.exists(candidate):
                continue

            with open(candidate, 'r', encoding='utf-8') as handle:
                raw_content = handle.read()

            # SEMS config files are flat key=value files. Wrap them in a section
            # so ConfigParser can read the same runtime config used by C++ code.
            if raw_content.lstrip().startswith('['):
                self.parser.read_string(raw_content)
            else:
                self.parser.read_string('[api]\n' + raw_content)

            self.config_file = candidate
            return

        # Use defaults if no config file exists.
        self._set_defaults()
    
    def _set_defaults(self):
        """Set default configuration values"""
        if not self.parser.has_section('api'):
            self.parser.add_section('api')
        self.parser.set('api', 'api_port', '8080')
        self.parser.set('api', 'auth_enabled', 'true')
        self.parser.set('api', 'auth_token', 'secret_token')
        self.parser.set('api', 'queue_directory', '/var/spool/sems/api_queue')
        self.parser.set('api', 'queue_path', '/var/spool/sems/api_queue')
    
    @property
    def api_port(self):
        """Get API port"""
        return int(self.parser.get('api', 'api_port', fallback='8080'))
    
    @property
    def auth_enabled(self):
        """Check if authentication is enabled"""
        return self._auth_enabled
    
    @auth_enabled.setter
    def auth_enabled(self, value):
        """Set authentication enabled/disabled (for testing)"""
        self._auth_enabled = bool(value)
    
    @property
    def auth_token(self):
        """Get authentication token"""
        return self.parser.get('api', 'auth_token', fallback='secret_token')
    
    @property
    def queue_path(self):
        """Get queue path"""
        return self.parser.get(
            'api',
            'queue_path',
            fallback=self.parser.get('api', 'queue_directory', fallback='/var/spool/sems/api_queue'))


def load_config(config_file=None):
    """Load configuration and return Config instance"""
    return Config(config_file)
