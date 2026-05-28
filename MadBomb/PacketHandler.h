#pragma once
#include "pch.h"

class GameSession;
using SessionPtr = shared_ptr<GameSession>;

class PacketHandler {
public:
    static void Handle(shared_ptr<GameSession> session, const MadBomb::Envelope& envelope);
    static void Send(shared_ptr<GameSession> session, const MadBomb::Envelope& envelope);
    static shared_ptr<SendBuffer> MakeSendBuffer(const MadBomb::Envelope& envelope);

private:
    static void Handle_C_CreateRoom  (shared_ptr<GameSession> session, const MadBomb::C_CreateRoom&  packet);
    static void Handle_C_JoinRoom    (shared_ptr<GameSession> session, const MadBomb::C_JoinRoom&    packet);
    static void Handle_C_LeaveRoom   (shared_ptr<GameSession> session, const MadBomb::C_LeaveRoom&   packet);
    static void Handle_C_ToggleReady (shared_ptr<GameSession> session, const MadBomb::C_ToggleReady& packet);
    static void Handle_C_UseCard     (shared_ptr<GameSession> session, const MadBomb::C_UseCard&     packet);

    static void SendError(shared_ptr<GameSession> session, const string& message);
};
