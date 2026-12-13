#ifndef ROOMS_PORTAL_H
#define ROOMS_PORTAL_H

#include <WebServer.h>
#include "RoomsConfig.h"
#include "EntityManager.h"

// Small web editor for rooms, served by the Cardputer on port 80 once it is
// connected to Home Assistant (the one-off SetupPortal has stopped by then).
//
//   GET  /              editor page (static HTML + JS)
//   GET  /api/entities  entities the device knows about, streamed as JSON
//   GET  /api/rooms     current room config
//   POST /api/rooms     replace room config (JSON body)
//
// There is no login: anyone on your LAN can edit rooms. It never exposes the
// Home Assistant token.
class RoomsPortal {
public:
    RoomsPortal(RoomsConfig& rooms, EntityManager& entities);

    void begin();
    void update();

private:
    void handleRoot();
    void handleEntities();
    void handleGetRooms();
    void handleSaveRooms();

    RoomsConfig& _rooms;
    EntityManager& _entities;
    WebServer _server;
};

#endif // ROOMS_PORTAL_H
