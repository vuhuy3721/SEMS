#!/usr/bin/env bash
set -euo pipefail

export PYTHONPATH="/usr/local/lib/sems/apps${PYTHONPATH:+:$PYTHONPATH}"
exec python3 -m api_call_trigger.api_server
