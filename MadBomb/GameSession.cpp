#include "pch.h"
#include "GameSession.h"
#include "PacketHandler.h"
#include "CoreGlobal.h"
#include "Game/RoomManager.h"

void GameSession::OnConnected() {
    LOG_INFO("GameSession connected, port=" << GetAddress().GetPort());
}

void GameSession::OnDisconnected() {
    LOG_INFO("GameSession disconnected: " << _playerId);
    if (!_playerId.empty())
        GRoomManager->LeaveRoom(_playerId);
}

void GameSession::OnRecv(BYTE* buffer, int32 len) {
    _recvBuf.insert(_recvBuf.end(), buffer, buffer + len);

    while (true) {
        if (_recvBuf.size() < 4) break;

        uint32 msgLen = 0;
        memcpy(&msgLen, _recvBuf.data(), 4);

        if (msgLen > 65536) {
            LOG_WARN("Oversized packet " << msgLen << " from " << _playerId);
            Disconnect();
            return;
        }

        if (_recvBuf.size() < 4 + static_cast<size_t>(msgLen)) break;

        MadBomb::Envelope env;
        if (env.ParseFromArray(_recvBuf.data() + 4, static_cast<int>(msgLen))) {
            auto self = static_pointer_cast<GameSession>(shared_from_this());
            PacketHandler::Handle(self, env);
        } else {
            LOG_WARN("Proto parse failed from " << _playerId);
        }

        _recvBuf.erase(_recvBuf.begin(), _recvBuf.begin() + 4 + msgLen);
    }
}
