#ifndef ROOMS_CONFIG_H
#define ROOMS_CONFIG_H

#include <Arduino.h>
#include <Preferences.h>
#include <vector>

// One entity shown on a room page, bound to a single keyboard key.
struct RoomItem {
    char key = 0;       // lowercase a-z or 0-9
    String entityId;    // e.g. "light.living_room"
    String label;       // optional short name; empty = use HA friendly name
};

struct Room {
    String name;
    std::vector<RoomItem> items;
};

// Rooms, their entities and key bindings. Stored as one JSON blob in its own
// NVS namespace ("rooms") so it never collides with ConfigManager's keys.
//
// JSON shape (also what the web editor GETs and POSTs):
// {"rooms":[{"name":"Living room","items":[{"key":"q","entity":"light.x","label":"Ceiling"}]}]}
class RoomsConfig {
public:
    void begin();

    const std::vector<Room>& rooms() const { return _rooms; }
    // Bumped on every successful save so views can redraw.
    uint32_t revision() const { return _revision; }

    String toJson() const;
    // Parses, validates and persists. On failure nothing changes and `error`
    // says why (shown in the web editor).
    bool saveJson(const String& json, String& error);

    // Keys that the room screen uses for navigation and therefore can't be bound.
    static bool isBindableKey(char c);
    static const char kInfoKey = 'i';  // reserved: shows the web address

private:
    // lenient: drop items on the reserved key (with a warning) instead of
    // failing, so an older stored config still loads.
    bool parse(const String& json, std::vector<Room>& out, String& error, bool lenient = false) const;

    Preferences _prefs;
    std::vector<Room> _rooms;
    uint32_t _revision = 0;
};

#endif // ROOMS_CONFIG_H
