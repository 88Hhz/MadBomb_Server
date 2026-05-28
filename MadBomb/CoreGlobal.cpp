#include "pch.h"
#include "CoreGlobal.h"
#include "Game/RoomManager.h"

RoomManager* GRoomManager = nullptr;

CoreGlobal::CoreGlobal() {
    _roomManager = make_unique<RoomManager>();
    GRoomManager = _roomManager.get();
    LOG_INFO("CoreGlobal initialized");
}

CoreGlobal::~CoreGlobal() {
    GRoomManager = nullptr;
    LOG_INFO("CoreGlobal destroyed");
}
