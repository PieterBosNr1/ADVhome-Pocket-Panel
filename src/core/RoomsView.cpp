#include "RoomsView.h"

// Larger, smooth font for readability; the rest of the app keeps the 6x8
// bitmap font, which draw() restores before returning.
static const lgfx::IFont* const kFont = &fonts::DejaVu12;     // header, messages
static const lgfx::IFont* const kRowFont = &fonts::DejaVu18;  // item rows, ~2x the 6x8 font
static const int kTabBarH = 16;     // drawn by TabController
static const int kHeaderTop = kTabBarH;
static const int kHeaderH = 18;
static const int kListTop = kHeaderTop + kHeaderH + 1;  // 35
static const int kRowH = 24;
static const int kVisibleRows = 4;  // (135 - kListTop) / kRowH
static const int kStateRight = 236;
static const uint16_t kDimGrey = 0x6B6D;

// Shortens text with ".." until it fits maxW pixels in the current font.
static String fitText(LGFX_Sprite* canvas, String text, int maxW) {
    if (maxW <= 0) return "";
    if (canvas->textWidth(text.c_str()) <= maxW) return text;
    while (text.length() > 0 && canvas->textWidth((text + "..").c_str()) > maxW) {
        text.remove(text.length() - 1);
    }
    return text + "..";
}

// Draws text word-wrapped to maxW, starting at (x, y); returns the next y.
static int drawWrapped(LGFX_Sprite* canvas, const String& text, int x, int y, int maxW, int lineH) {
    String line;
    int start = 0;
    while (start <= (int)text.length()) {
        int sp = text.indexOf(' ', start);
        if (sp < 0) sp = text.length();
        String word = text.substring(start, sp);
        String trial = line.isEmpty() ? word : line + " " + word;
        if (!line.isEmpty() && canvas->textWidth(trial.c_str()) > maxW) {
            canvas->drawString(line, x, y);
            y += lineH;
            line = word;
        } else {
            line = trial;
        }
        start = sp + 1;
    }
    if (!line.isEmpty()) { canvas->drawString(line, x, y); y += lineH; }
    return y;
}

RoomsView::RoomsView(RoomsConfig& rooms, EntityManager& entities,
                     std::function<void(const String&)> onActivate,
                     std::function<String()> getConfigUrl,
                     std::function<void(const String&)> onOpen,
                     std::function<void(const String&, int)> onAdjust)
    : _rooms(rooms), _entities(entities), _onActivate(onActivate), _getConfigUrl(getConfigUrl),
      _onOpen(onOpen), _onAdjust(onAdjust) {}

void RoomsView::clampRoom() {
    int count = (int)_rooms.rooms().size();
    if (_seenRevision != _rooms.revision()) {
        _seenRevision = _rooms.revision();
        _scroll = 0;
        _lastRow = -1;
    }
    if (count == 0) { _roomIndex = 0; return; }
    if (_roomIndex >= count) _roomIndex = count - 1;
    if (_roomIndex < 0) _roomIndex = 0;
}

void RoomsView::onExit() {
    _infoOpen = false;  // Tab switches away: don't come back to a stale box
}

void RoomsView::onEnter() {
    _infoOpen = false;
    clampRoom();
}

// Colour and text for the right-hand state column.
static void stateStyle(const Entity& e, const EntityManager& entities, String& text, uint16_t& color) {
    const String& s = e.state;
    text = s;
    color = TFT_LIGHTGREY;
    if (s == "on" || s == "open" || s == "unlocked" || s == "playing") color = TFT_YELLOW;
    else if (s == "off" || s == "closed" || s == "locked" || s == "idle" || s == "paused" || s == "standby") color = kDimGrey;
    else if (s == "unavailable" || s == "unknown") { color = TFT_RED; text = "n/a"; }
    // Scenes, scripts, buttons and automations report a timestamp or on/off
    // that means nothing on a panel; show what the key does instead.
    if (e.domain == "scene" || e.domain == "button" || e.domain == "automation") { text = "run"; color = TFT_CYAN; }
    if (e.domain == "script") { text = (s == "on") ? "running" : "run"; color = TFT_CYAN; }
    if (e.domain == "light" && s == "on") {
        LightState light;
        if (entities.getLightState(e.id, light) && light.dimmable && light.brightness > 0) {
            text = String(light.percent()) + "%";
        }
    }
    if (text.length() > 9) text = text.substring(0, 9);
}

void RoomsView::draw(DisplayManager& display) {
    drawRooms(display);
    if (_infoOpen) drawInfo(display);
}

// Overlay with the editor's addresses, drawn over the room page.
void RoomsView::drawInfo(DisplayManager& display) {
    auto canvas = display.getCanvas();
    canvas->setFont(kFont);
    canvas->setTextDatum(top_left);
    const int lh = canvas->fontHeight() + 3;
    const int x = 12, y = 26, w = 216, h = 4 * lh + 14;
    canvas->fillRoundRect(x, y, w, h, 5, TFT_BLACK);
    canvas->drawRoundRect(x, y, w, h, 5, TFT_CYAN);
    int ty = y + 7;
    canvas->setTextColor(TFT_WHITE);
    canvas->drawString("Edit rooms in your browser:", x + 8, ty); ty += lh;
    canvas->setTextColor(TFT_CYAN);
    canvas->drawString("http://pocketpanel.local/", x + 8, ty); ty += lh;
    String url = _getConfigUrl ? _getConfigUrl() : String("http://<device-ip>/");
    canvas->drawString(fitText(canvas, url, w - 16), x + 8, ty); ty += lh;
    canvas->setTextColor(kDimGrey);
    canvas->drawString("Any key closes this", x + 8, ty);
    canvas->setFont(&fonts::Font0);
}

void RoomsView::drawRooms(DisplayManager& display) {
    auto canvas = display.getCanvas();
    clampRoom();
    const auto& rooms = _rooms.rooms();

    // Restore the app's default font and alignment on every return path.
    struct FontScope {
        LGFX_Sprite* c;
        ~FontScope() { c->setFont(&fonts::Font0); c->setTextDatum(top_left); c->setTextSize(1); }
    } scope{canvas};
    canvas->setTextSize(1);
    canvas->setFont(kFont);
    canvas->setTextDatum(top_left);
    const int lineH = canvas->fontHeight() + 2;

    if (rooms.empty()) {
        int y = kTabBarH + 6;
        canvas->setTextColor(TFT_WHITE);
        y = drawWrapped(canvas, "No rooms set up yet.", 5, y, 230, lineH) + 4;
        canvas->setTextColor(TFT_LIGHTGREY);
        y = drawWrapped(canvas, "On your phone or laptop, open:", 5, y, 230, lineH);
        canvas->setTextColor(TFT_CYAN);
        String url = _getConfigUrl ? _getConfigUrl() : String("http://<device-ip>/");
        canvas->drawString(fitText(canvas, url, 230), 5, y);
        y += lineH + 4;
        canvas->setTextColor(kDimGrey);
        drawWrapped(canvas, "Add rooms, pick entities and give each one a key. i = info", 5, y, 230, lineH);
        return;
    }

    const Room& room = rooms[_roomIndex];

    // Header: "< Living room      ^v  2/4 >"
    canvas->fillRect(0, kHeaderTop, 240, kHeaderH, 0x10A2);
    canvas->setTextDatum(middle_left);
    const int hy = kHeaderTop + kHeaderH / 2;
    canvas->setTextColor(rooms.size() > 1 ? TFT_CYAN : kDimGrey);
    canvas->drawString("<", 4, hy);
    canvas->setTextDatum(middle_right);
    canvas->drawString(">", 236, hy);
    String pos = String(_roomIndex + 1) + "/" + String(rooms.size());
    canvas->setTextColor(kDimGrey);
    int posRight = 236 - canvas->textWidth(">") - 6;
    canvas->drawString(pos, posRight, hy);
    int rightEdge = posRight - canvas->textWidth(pos.c_str()) - 4;
    // Scroll hints
    bool up = _scroll > 0;
    bool down = _scroll + kVisibleRows < (int)room.items.size();
    if (up || down) {
        String hint = String(up ? "^" : " ") + (down ? "v" : " ");
        canvas->drawString(hint, rightEdge, hy);
        rightEdge -= canvas->textWidth(hint.c_str()) + 4;
    }
    canvas->setTextDatum(middle_left);
    canvas->setTextColor(TFT_WHITE);
    int nameX = 4 + canvas->textWidth("<") + 6;
    canvas->drawString(fitText(canvas, room.name, rightEdge - nameX), nameX, hy);

    if (room.items.empty()) {
        canvas->setTextDatum(top_left);
        canvas->setTextColor(TFT_LIGHTGREY);
        drawWrapped(canvas, "No entities in this room yet. Press i for the web address.", 5, kListTop + 6, 230, lineH);
        return;
    }

    canvas->setFont(kRowFont);
    bool flashing = millis() < _flashUntil;
    for (int row = 0; row < kVisibleRows; row++) {
        int idx = _scroll + row;
        if (idx >= (int)room.items.size()) break;
        const RoomItem& item = room.items[idx];
        int y = kListTop + row * kRowH;
        int cy = y + kRowH / 2;

        if (flashing && idx == _flashRow) {
            canvas->fillRect(0, y, 240, kRowH, 0x2945);
        }

        // Key badge; blue on the last-pressed row (what + and - adjust).
        canvas->fillRoundRect(2, y + 2, 21, 20, 4, idx == _lastRow ? TFT_BLUE : TFT_DARKGREY);
        canvas->setTextDatum(middle_center);
        canvas->setTextColor(TFT_WHITE);
        char keyStr[2] = {(char)toupper((unsigned char)item.key), 0};
        canvas->drawString(keyStr, 13, cy + 1);

        auto it = _entities.getEntitiesMap().find(item.entityId);
        String label;
        String stateText;
        uint16_t stateColor;
        if (it == _entities.getEntitiesMap().end()) {
            label = item.label.isEmpty() ? item.entityId : item.label;
            stateText = "?";
            stateColor = TFT_RED;
        } else {
            label = item.label.isEmpty() ? it->second.friendlyName : item.label;
            stateStyle(it->second, _entities, stateText, stateColor);
        }

        canvas->setTextDatum(middle_right);
        canvas->setTextColor(stateColor);
        canvas->drawString(stateText, kStateRight, cy);
        int stateLeft = kStateRight - canvas->textWidth(stateText.c_str());

        canvas->setTextDatum(middle_left);
        canvas->setTextColor(TFT_WHITE);
        canvas->drawString(fitText(canvas, label, stateLeft - 6 - 28), 28, cy);
    }
}

bool RoomsView::handleInput(KeyboardManager& keyboard) {
    clampRoom();
    // While the info box is up, the next NEW key press only closes it.
    // Edges only: hasActivity() is also true while a key is merely held, so
    // the still-held i would close the box on the very next frame.
    if (_infoOpen) {
        bool pressed = !keyboard.getNewChars().empty() ||
            keyboard.wasEnterPressed() || keyboard.wasSpacePressed() ||
            keyboard.wasBackspacePressed() || keyboard.wasEscPressed() ||
            keyboard.wasUpPressed() || keyboard.wasDownPressed() ||
            keyboard.wasLeftPressed() || keyboard.wasRightPressed() ||
            keyboard.wasPlusPressed() || keyboard.wasMinusPressed() ||
            keyboard.wasGoPressed();
        if (pressed) { _infoOpen = false; return true; }
        return false;
    }
    if (!keyboard.isCtrlHeld()) {
        for (char c : keyboard.getNewChars()) {
            if (tolower((unsigned char)c) == RoomsConfig::kInfoKey) { _infoOpen = true; return true; }
        }
    }
    const auto& rooms = _rooms.rooms();
    if (rooms.empty()) return false;
    int count = (int)rooms.size();
    bool handled = false;

    if (keyboard.wasLeftPressed()) {
        _roomIndex = (_roomIndex - 1 + count) % count;
        _scroll = 0;
        _lastRow = -1;
        handled = true;
    } else if (keyboard.wasRightPressed()) {
        _roomIndex = (_roomIndex + 1) % count;
        _scroll = 0;
        _lastRow = -1;
        handled = true;
    }

    const Room& room = rooms[_roomIndex];
    int maxScroll = (int)room.items.size() - kVisibleRows;
    if (maxScroll < 0) maxScroll = 0;
    if (keyboard.wasUpPressed() && _scroll > 0) { _scroll--; handled = true; }
    if (keyboard.wasDownPressed() && _scroll < maxScroll) { _scroll++; handled = true; }

    // Ctrl/Fn combos belong to the rest of the app; only plain presses act.
    if (!keyboard.isCtrlHeld()) {
        // + and - adjust the entity whose key was pressed last (brightness,
        // volume, ...). One step per press: a held key would flood HA with calls.
        if (_lastRow >= 0 && _lastRow < (int)room.items.size() && _onAdjust) {
            if (keyboard.wasPlusPressed()) { _onAdjust(room.items[_lastRow].entityId, 1); handled = true; }
            else if (keyboard.wasMinusPressed()) { _onAdjust(room.items[_lastRow].entityId, -1); handled = true; }
        }
        for (char c : keyboard.getNewChars()) {
            // Shift+key (an uppercase letter) opens the detail view instead.
            bool open = (c >= 'A' && c <= 'Z');
            char k = (char)tolower((unsigned char)c);
            if (!RoomsConfig::isBindableKey(k)) continue;
            for (size_t i = 0; i < room.items.size(); i++) {
                if (room.items[i].key != k) continue;
                _lastRow = (int)i;
                if (open) {
                    if (_onOpen) _onOpen(room.items[i].entityId);
                    handled = true;
                    break;
                }
                if (_onActivate) _onActivate(room.items[i].entityId);
                _flashRow = (int)i;
                _flashUntil = millis() + 300;
                // Bring the row into view if it is scrolled off.
                if ((int)i < _scroll) _scroll = (int)i;
                if ((int)i >= _scroll + kVisibleRows) _scroll = (int)i - kVisibleRows + 1;
                handled = true;
                break;
            }
        }
    }
    return handled;
}
