# Backlog

## MQTT: Cardputer as a Home Assistant device

- **Prerequisite:** set up MQTT in Home Assistant (Mosquitto broker add-on, the MQTT
  integration, and an HA user for the Cardputer). This was a hassle before, so write
  a step-by-step guide when we pick this up.
- The Cardputer announces itself via MQTT discovery
  (`homeassistant/<component>/<node>/config`) and shows up as a real device, no YAML.
- **Sensors:** battery %, Wi-Fi RSSI, current room, last key pressed (an event/sensor
  usable as an automation trigger, e.g. "Q on the Cardputer turns on a scene").
- **Controls from HA:** screen brightness (number), show-message text (text entity
  shown as an overlay), restart (button).
- **Open questions:** broker credentials in `secrets.h`; RAM/flash cost of an MQTT
  client (e.g. PubSubClient) with flash already at ~86%.

## Rooms follow-ups

- Optional: slow auto-repeat while + / - is held on the Rooms screen (currently one
  step per press, to avoid flooding HA with service calls).
