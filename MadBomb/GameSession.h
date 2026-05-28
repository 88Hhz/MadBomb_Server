#pragma once
#include "pch.h"
#include "../ServerCore/Session.h"

class GameSession : public Session {
public:
    ~GameSession() { LOG_INFO("GameSession destroyed: " << _playerId); }

    void SetPlayerId(const string& id) { _playerId = id; }
    const string& GetPlayerId() const  { return _playerId; }

protected:
    void OnConnected()    override;
    void OnDisconnected() override;
    void OnRecv(BYTE* buffer, int32 len) override;
    void OnSend(int32 len) override {}

private:
    string       _playerId;
    vector<BYTE> _recvBuf;
};
