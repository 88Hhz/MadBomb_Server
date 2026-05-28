#pragma once

class RoomManager;

extern RoomManager* GRoomManager;

class CoreGlobal {
public:
     CoreGlobal();
    ~CoreGlobal();

private:
    unique_ptr<RoomManager> _roomManager;
};
