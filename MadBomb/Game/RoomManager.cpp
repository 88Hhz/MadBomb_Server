#include "pch.h"
#include "RoomManager.h"

GameRoom* RoomManager::CreateRoom(SessionPtr session, const string& playerId,
                                   const string& roomName, int32 maxPlayers) {
    WRITE_LOCK;

    if (_playerToRoom.count(playerId)) {
        LOG_WARN("CreateRoom: " << playerId << " already in a room");
        return nullptr;
    }

    int32 capped = max(MIN_ROOM_PLAYERS, min(maxPlayers, MAX_ROOM_PLAYERS));

    string roomId = GenerateRoomId();
    auto room     = make_unique<GameRoom>(roomId, roomName, capped);
    GameRoom* ptr = room.get();

    string code = room->Code();
    _rooms[roomId]  = move(room);
    _codeToId[code] = roomId;

    ptr->AddPlayer(session, playerId);
    _playerToRoom[playerId] = roomId;

    LOG_INFO("RoomManager: created room [" << roomId << "] code=" << code);
    return ptr;
}

bool RoomManager::JoinRoom(SessionPtr session, const string& playerId, const string& roomCode) {
    WRITE_LOCK;

    if (_playerToRoom.count(playerId)) {
        LOG_WARN("JoinRoom: " << playerId << " already in a room");
        return false;
    }

    auto codeIt = _codeToId.find(roomCode);
    if (codeIt == _codeToId.end()) return false;

    auto roomIt = _rooms.find(codeIt->second);
    if (roomIt == _rooms.end()) return false;

    GameRoom* room = roomIt->second.get();
    if (room->Phase() != RoomPhase::Waiting || room->IsFull()) return false;

    if (!room->AddPlayer(session, playerId)) return false;

    _playerToRoom[playerId] = room->Id();
    LOG_INFO("RoomManager: " << playerId << " joined room [" << room->Id() << "]");
    return true;
}

bool RoomManager::LeaveRoom(const string& playerId) {
    WRITE_LOCK;

    auto pit = _playerToRoom.find(playerId);
    if (pit == _playerToRoom.end()) return false;

    string roomId = pit->second;
    _playerToRoom.erase(pit);

    auto roomIt = _rooms.find(roomId);
    if (roomIt == _rooms.end()) return true;

    GameRoom* room = roomIt->second.get();
    room->RemovePlayer(playerId);

    TryDeleteRoom(roomId);
    return true;
}

GameRoom* RoomManager::FindRoomByPlayer(const string& playerId) {
    WRITE_LOCK;
    auto it = _playerToRoom.find(playerId);
    if (it == _playerToRoom.end()) return nullptr;
    auto rit = _rooms.find(it->second);
    return rit != _rooms.end() ? rit->second.get() : nullptr;
}

GameRoom* RoomManager::FindRoomByCode(const string& code) {
    WRITE_LOCK;
    auto it = _codeToId.find(code);
    if (it == _codeToId.end()) return nullptr;
    auto rit = _rooms.find(it->second);
    return rit != _rooms.end() ? rit->second.get() : nullptr;
}

void RoomManager::TryDeleteRoom(const string& roomId) {
    auto it = _rooms.find(roomId);
    if (it == _rooms.end()) return;
    if (it->second->PlayerCount() > 0) return;

    _codeToId.erase(it->second->Code());
    _rooms.erase(it);
    LOG_INFO("RoomManager: room [" << roomId << "] deleted (empty)");
}

string RoomManager::GenerateRoomId() {
    static atomic<uint32> counter{ 1 };
    stringstream ss;
    ss << "room_" << counter.fetch_add(1);
    return ss.str();
}

void RoomManager::TickAll() {
    // 락 해제 후 틱 처리 (룸 락과 중첩 방지)
    vector<GameRoom*> snapshot;
    {
        WRITE_LOCK;
        snapshot.reserve(_rooms.size());
        for (auto& [id, room] : _rooms)
            snapshot.push_back(room.get());
    }
    for (GameRoom* room : snapshot)
        room->TickTurnTimer();
}
