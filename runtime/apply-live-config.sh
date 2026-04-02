#!/usr/bin/env bash
set -euo pipefail

SEMS_CONF="/etc/sems/sems.conf"
API_CONF="/etc/sems/etc/api_call_trigger.conf"
IVR_CONF="/etc/sems/etc/ivr_system.conf"
QUEUE_DIR="/var/spool/sems/api_queue"

if [[ ! -f "$SEMS_CONF" ]]; then
  echo "Missing $SEMS_CONF"
  exit 1
fi

cp "$SEMS_CONF" "$SEMS_CONF.bak.$(date +%Y%m%d%H%M%S)"

sed -i \
  -e 's/^load_plugins=.*/load_plugins=wav;gsm;ilbc;api_call_trigger/' \
  -e 's/^fork=.*/fork=no/' \
  -e 's/^stderr=.*/stderr=yes/' \
  -e 's/^loglevel=.*/loglevel=3/' \
  "$SEMS_CONF"

mkdir -p "$QUEUE_DIR"
chmod 755 "$QUEUE_DIR"

if [[ ! -f "$API_CONF" && -f /etc/sems/etc/api_call_trigger.conf.dist ]]; then
  cp /etc/sems/etc/api_call_trigger.conf.dist "$API_CONF"
fi

if [[ ! -f "$IVR_CONF" && -f /etc/sems/etc/ivr_system.conf.dist ]]; then
  cp /etc/sems/etc/ivr_system.conf.dist "$IVR_CONF"
fi

if [[ -f "$IVR_CONF" ]]; then
  sed -i \
    -e 's|^default_audio_file=.*|default_audio_file=/usr/local/lib/sems/audio/default_en.wav|' \
    -e 's|^audio_path=.*|audio_path=/usr/local/lib/sems/audio/|' \
    -e 's|^fallback_audio_file=.*|fallback_audio_file=/usr/local/lib/sems/audio/default_en.wav|' \
    "$IVR_CONF"
fi

echo "Updated $SEMS_CONF"
echo "Ensured $QUEUE_DIR exists"
echo "Ensured $API_CONF exists"
echo "Ensured $IVR_CONF uses built-in SEMS default_en.wav"
echo
grep -E '^(plugin_path|plugin_config_path|load_plugins|application|fork|stderr|loglevel)=' "$SEMS_CONF"
