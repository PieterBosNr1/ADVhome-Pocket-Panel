#include "RoomsConfig.h"
#include <ArduinoJson.h>

static const char* kNamespace = "rooms";
static const char* kKey = "json";
static const size_t kMaxJsonBytes = 16 * 1024;
static const size_t kMaxRooms = 20;
static const size_t kMaxItemsPerRoom = 35;  // a-z + 0-9, minus the info key

bool RoomsConfig::isBindableKey(char c) {
    if (c == kInfoKey) return false;
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

void RoomsConfig::begin() {
    _prefs.begin(kNamespace, false);
    size_t len = _prefs.isKey(kKey) ? _prefs.getBytesLength(kKey) : 0;
    if (len == 0 || len > kMaxJsonBytes) return;

    std::vector<char> buf(len + 1, 0);
    _prefs.getBytes(kKey, buf.data(), len);
    String error;
    std::vector<Room> parsed;
    if (parse(String(buf.data()), parsed, error, true)) {
        _rooms = std::move(parsed);
        _revision++;
    } else {
        Serial.println("[Rooms] Stored config ignored: " + error);
    }
}

bool RoomsConfig::parse(const String& json, std::vector<Room>& out, String& error, bool lenient) const {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        error = String("Invalid JSON: ") + err.c_str();
        return false;
    }
    JsonArray rooms = doc["rooms"].as<JsonArray>();
    if (rooms.isNull()) {
        error = "Missing \"rooms\" array";
        return false;
    }
    if (rooms.size() > kMaxRooms) {
        error = "Too many rooms (max " + String(kMaxRooms) + ")";
        return false;
    }

    out.clear();
    for (JsonObject r : rooms) {
        Room room;
        room.name = r["name"] | "";
        room.name.trim();
        if (room.name.isEmpty()) {
            error = "Every room needs a name";
            return false;
        }
        JsonArray items = r["items"].as<JsonArray>();
        if (items.size() > kMaxItemsPerRoom + (lenient ? 1 : 0)) {
            error = room.name + ": too many entities";
            return false;
        }
        bool used[128] = {false};
        for (JsonObject it : items) {
            RoomItem item;
            const char* key = it["key"] | "";
            item.key = (char)tolower((unsigned char)key[0]);
            item.entityId = it["entity"] | "";
            item.label = it["label"] | "";
            item.entityId.trim();
            item.label.trim();
            if (item.entityId.isEmpty()) {
                error = room.name + ": an entry has no entity";
                return false;
            }
            if (item.key == kInfoKey) {
                if (lenient) {
                    Serial.println("[Rooms] Dropped " + item.entityId + " in " + room.name +
                                   ": key i is reserved for the info screen");
                    continue;
                }
                error = room.name + ": i is reserved for the info screen (" + item.entityId + ")";
                return false;
            }
            if (!isBindableKey(item.key)) {
                error = room.name + ": key for " + item.entityId + " must be a-z or 0-9";
                return false;
            }
            if (used[(int)item.key]) {
                error = room.name + ": key '" + String(item.key) + "' is used twice";
                return false;
            }
            used[(int)item.key] = true;
            room.items.push_back(item);
        }
        out.push_back(room);
    }
    return true;
}

String RoomsConfig::toJson() const {
    JsonDocument doc;
    JsonArray rooms = doc["rooms"].to<JsonArray>();
    for (const auto& room : _rooms) {
        JsonObject r = rooms.add<JsonObject>();
        r["name"] = room.name;
        JsonArray items = r["items"].to<JsonArray>();
        for (const auto& item : room.items) {
            JsonObject it = items.add<JsonObject>();
            it["key"] = String(item.key);
            it["entity"] = item.entityId;
            it["label"] = item.label;
        }
    }
    String out;
    serializeJson(doc, out);
    return out;
}

bool RoomsConfig::saveJson(const String& json, String& error) {
    if (json.length() > kMaxJsonBytes) {
        error = "Config too large";
        return false;
    }
    std::vector<Room> parsed;
    if (!parse(json, parsed, error)) return false;

    _rooms = std::move(parsed);
    // Re-serialise so what is stored is normalised (lowercase keys, trimmed).
    String normalised = toJson();
    if (_prefs.putBytes(kKey, normalised.c_str(), normalised.length()) != normalised.length()) {
        error = "Saving to flash failed";
        return false;
    }
    _revision++;
    return true;
}
