#ifndef ROOMS_VIEW_H
#define ROOMS_VIEW_H

#include "View.h"
#include "RoomsConfig.h"
#include "EntityManager.h"
#include <functional>

// One page per configured room. Left/right switch rooms, each bound letter or
// digit key triggers its entity (toggle, or press/turn_on for scenes, scripts
// and buttons). Shift+key opens the entity's detail view instead, and + / -
// dim (or change the volume of) the entity whose key was pressed last.
// Up/down scroll when a room has more rows than fit.
class RoomsView : public View {
public:
    RoomsView(RoomsConfig& rooms, EntityManager& entities,
              std::function<void(const String&)> onActivate,
              std::function<String()> getConfigUrl,
              std::function<void(const String&)> onOpen,
              std::function<void(const String&, int)> onAdjust);

    void onEnter() override;
    void onExit() override;
    void showInfo() { _infoOpen = true; }
    void draw(DisplayManager& display) override;
    bool handleInput(KeyboardManager& keyboard) override;

private:
    void clampRoom();
    void drawRooms(DisplayManager& display);
    void drawInfo(DisplayManager& display);

    // "i" shows the editor's web address; the next key press closes it.
    bool _infoOpen = false;

    RoomsConfig& _rooms;
    EntityManager& _entities;
    std::function<void(const String&)> _onActivate;
    std::function<String()> _getConfigUrl;
    std::function<void(const String&)> _onOpen;
    std::function<void(const String&, int)> _onAdjust;

    // The item whose key was pressed last in this room; + and - adjust it.
    int _lastRow = -1;

    int _roomIndex = 0;
    int _scroll = 0;
    uint32_t _seenRevision = 0;

    // Brief highlight of the row whose key was just pressed.
    int _flashRow = -1;
    uint32_t _flashUntil = 0;
};

#endif // ROOMS_VIEW_H
