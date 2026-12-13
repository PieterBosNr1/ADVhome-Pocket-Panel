#ifndef ROOMS_PORTAL_H
#define ROOMS_PORTAL_H

#include <WebServer.h>
#include "RoomsConfig.h"
#include "EntityManager.h"
#include "DisplayManager.h"

// Small web editor for rooms, served by the Cardputer on port 80 once it is
// connected to Home Assistant (the one-off SetupPortal has stopped by then).
//
//   GET  /              editor page (static HTML + JS)
//   GET  /api/entities  entities the device knows about, streamed as JSON
//   GET  /api/rooms     current room config
//   POST /api/rooms     replace room config (JSON body)
//   GET  /screenshot.bmp  the current screen as a 24-bit BMP
//
// There is no login: anyone on your LAN can edit rooms. It never exposes the
// Home Assistant token.
class RoomsPortal {
public:
    RoomsPortal(RoomsConfig& rooms, EntityManager& entities, DisplayManager& display);

    void begin();
    void update();

private:
    void handleRoot();
    void handleEntities();
    void handleGetRooms();
    void handleSaveRooms();
    void handleScreenshot();

    RoomsConfig& _rooms;
    EntityManager& _entities;
    DisplayManager& _display;
    WebServer _server;
};

#endif // ROOMS_PORTAL_H
