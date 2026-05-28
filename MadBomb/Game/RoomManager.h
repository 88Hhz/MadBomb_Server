#pragma once
#include "../pch.h"
#include "GameRoom.h"

class RoomManager {
public:
    GameRoom* CreateRoom(SessionPtr session, const string& playerId,
                         const string& roomName, int32 maxPlayers);

    bool JoinRoom(SessionPtr session, const string& playerId, const string& roomCode);

    bool LeaveRoom(const string& playerId);

    GameRoom* FindRoomByPlayer(const string& playerId);

    GameRoom* FindRoomByCode(const string& code);

    void TickAll();

private:
    void TryDeleteRoom(const string& roomId);
    string GenerateRoomId();

    USE_LOCK;

    unordered_map<string, unique_ptr<GameRoom>> _rooms;
    unordered_map<string, string>               _codeToId;
    unordered_map<string, string>               _playerToRoom;
};
