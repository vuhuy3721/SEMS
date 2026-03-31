#!/usr/bin/env python3
"""
Script to create IVR-enabled call requests in the queue system.
This script generates JSON files for the SEMS IVR system that include audio file specifications.
"""

import json
import sys
import os
import argparse
from datetime import datetime

def create_ivr_call_request(destination, audio_file, queue_directory="./sems_api_queue"):
    """
    Create a JSON file for an IVR-enabled call request in the queue directory.
    
    Args:
        destination (str): The destination phone number or SIP URI
        audio_file (str): Path to the audio file to be played during the call
        queue_directory (str): Directory where queue files are stored
    """
    
    # Ensure the queue directory exists
    os.makedirs(queue_directory, exist_ok=True)
    
    # Create the call request data with IVR information
    call_request = {
        "destination": destination,
        "ivr_audio_file": audio_file,  # Key parameter for IVR functionality
        "timestamp": datetime.now().isoformat(),
        "request_type": "ivr_call"
    }
    
    # Generate a unique filename using timestamp
    filename = f"ivr_call_{int(datetime.now().timestamp())}_{destination.replace('+', '').replace('@', '_').replace('.', '_')}.json"
    filepath = os.path.join(queue_directory, filename)
    
    # Write the JSON to the file
    with open(filepath, 'w', encoding='utf-8') as f:
        json.dump(call_request, f, indent=2)
    
    print(f"IVR call request created: {filepath}")
    print(f"Destination: {destination}")
    print(f"Audio file: {audio_file}")
    print(f"Queue directory: {queue_directory}")
    
    return filepath

def main():
    parser = argparse.ArgumentParser(description='Create IVR-enabled call request for SEMS')
    parser.add_argument('destination', help='Destination phone number or SIP URI')
    parser.add_argument('audio_file', help='Path to the audio file to play during the call')
    parser.add_argument('--queue-dir', '-q', default='./sems_api_queue', 
                        help='Queue directory (default: ./sems_api_queue)')
    
    args = parser.parse_args()
    
    try:
        filepath = create_ivr_call_request(args.destination, args.audio_file, args.queue_dir)
        print(f"\nSuccess: IVR call request file created at {filepath}")
        print("The SEMS API Call Trigger module will process this file when available.")
    except Exception as e:
        print(f"Error creating IVR call request: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()