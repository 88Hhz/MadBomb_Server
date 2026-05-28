#include "pch.h"
#include "PacketHandler.h"
#include "GameSession.h"
#include "CoreGlobal.h"
#include "Game/RoomManager.h"
#include "Game/GameRoom.h"

void PacketHandler::Handle(shared_ptr<GameSession> session, const MadBomb::Envelope& envelope) {
    switch (envelope.payload_case()) {
        case MadBomb::Envelope::kCCreateRoom:
            Handle_C_CreateRoom(session, envelope.c_create_room());
            break;
        case MadBomb::Envelope::kCJoinRoom:
            Handle_C_JoinRoom(session, envelope.c_join_room());
            break;
        case MadBomb::Envelope::kCLeaveRoom:
            Handle_C_LeaveRoom(session, envelope.c_leave_room());
            break;
        case MadBomb::Envelope::kCToggleReady:
            Handle_C_ToggleReady(session, envelope.c_toggle_ready());
            break;
        case MadBomb::Envelope::kCUseCard:
            Handle_C_UseCard(session, envelope.c_use_card());
            break;
        default:
            LOG_WARN("PacketHandler: unknown payload_case " << envelope.payload_case());
            break;
    }
}

void PacketHandler::Handle_C_CreateRoom(shared_ptr<GameSession> session,
                                         const MadBomb::C_CreateRoom& packet) {
    const string& playerId = packet.player_id();
    if (playerId.empty()) { SendError(session, "player_id required"); return; }

    session->SetPlayerId(playerId);

    GameRoom* room = GRoomManager->CreateRoom(session, playerId, packet.room_name(), packet.max_players());

    MadBomb::Envelope response;
    auto* createRoomResp = response.mutable_s_create_room();
    if (room) {
        createRoomResp->set_success(true);
        createRoomResp->mutable_room()->set_room_code(room->Code());
        createRoomResp->mutable_room()->set_room_id(room->Id());
    } else {
        createRoomResp->set_success(false);
        createRoomResp->set_error("Could not create room");
    }
    Send(session, response);
}

void PacketHandler::Handle_C_JoinRoom(shared_ptr<GameSession> session,
                                       const MadBomb::C_JoinRoom& packet) {
    const string& playerId = packet.player_id();
    if (playerId.empty()) { SendError(session, "player_id required"); return; }

    session->SetPlayerId(playerId);

    bool ok = GRoomManager->JoinRoom(session, playerId, packet.room_code());
    if (!ok)
        SendError(session, "Room not found or full");
}

void PacketHandler::Handle_C_LeaveRoom(shared_ptr<GameSession> session,
                                        const MadBomb::C_LeaveRoom& packet) {
    const string& playerId = packet.player_id().empty() ? session->GetPlayerId() : packet.player_id();
    GRoomManager->LeaveRoom(playerId);
}

void PacketHandler::Handle_C_ToggleReady(shared_ptr<GameSession> session,
                                          const MadBomb::C_ToggleReady& packet) {
    const string& playerId = packet.player_id().empty() ? session->GetPlayerId() : packet.player_id();

    GameRoom* room = GRoomManager->FindRoomByPlayer(playerId);
    if (!room) { SendError(session, "Not in a room"); return; }

    room->ToggleReady(playerId);
}

void PacketHandler::Handle_C_UseCard(shared_ptr<GameSession> session,
                                      const MadBomb::C_UseCard& packet) {
    const string& playerId = packet.player_id().empty() ? session->GetPlayerId() : packet.player_id();

    GameRoom* room = GRoomManager->FindRoomByPlayer(playerId);
    if (!room) { SendError(session, "Not in a room"); return; }

    room->HandleCardUse(playerId, packet.card_id());
}

shared_ptr<SendBuffer> PacketHandler::MakeSendBuffer(const MadBomb::Envelope& envelope) {
    string serialized = envelope.SerializeAsString();
    uint32 msgLength  = static_cast<uint32>(serialized.size());

    auto sendBuffer = make_shared<SendBuffer>(4 + static_cast<int32>(msgLength));
    memcpy(sendBuffer->Buffer(),     &msgLength,            4);
    memcpy(sendBuffer->Buffer() + 4, serialized.data(), msgLength);
    sendBuffer->Close(4 + static_cast<int32>(msgLength));
    return sendBuffer;
}

void PacketHandler::Send(shared_ptr<GameSession> session, const MadBomb::Envelope& envelope) {
    if (!session) return;
    session->Send(MakeSendBuffer(envelope));
}

void PacketHandler::SendError(shared_ptr<GameSession> session, const string& message) {
    MadBomb::Envelope envelope;
    envelope.mutable_s_error()->set_message(message);
    Send(session, envelope);
}
