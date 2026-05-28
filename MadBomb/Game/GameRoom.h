#pragma once
#include "../pch.h"
#include "GameState.h"
#include "CardCatalog.h"
#include <chrono>

class GameSession;
using SessionPtr = shared_ptr<GameSession>;

constexpr int32 PLAYER_MAX_HP    = 20;
constexpr int32 MIN_ROOM_PLAYERS = 2;
constexpr int32 MAX_ROOM_PLAYERS = 4;
constexpr int32 TURN_TIMEOUT_SEC = 30;

using Clock = std::chrono::steady_clock;

struct GamePlayer {
    string     id;
    SessionPtr session;
    int32      seat  = -1;
    bool       ready = false;
    int32      hp    = PLAYER_MAX_HP;
    bool       alive = true;
    vector<int32> hand;
};

enum class RoomPhase { Waiting, InGame, Ended };

using SendPair = pair<SessionPtr, MadBomb::Envelope>;

class GameRoom {
public:
    GameRoom(string id, string name, int32 maxPlayers);

    const string& Id()    const { return _id; }
    const string& Code()  const { return _code; }
    const string& Name()  const { return _name; }
    RoomPhase     Phase() const { return _phase; }
    int32  PlayerCount()  const { return static_cast<int32>(_players.size()); }
    bool   IsFull()       const { return PlayerCount() >= _maxPlayers; }

    bool AddPlayer(SessionPtr session, const string& playerId);
    bool RemovePlayer(const string& playerId);
    void ToggleReady(const string& playerId);
    void HandleCardUse(const string& playerId, int32 cardId);
    void TickTurnTimer();

    USE_LOCK;

private:
    void InternalTryStart(vector<SendPair>& out);
    void InternalStartTurn(vector<SendPair>& out);
    void InternalApplyCard(GamePlayer& player, const CardDef& card,
                           bool blocked, bool& outReflect,
                           vector<SendPair>& out);
    void InternalCheckGameOver(vector<SendPair>& out);

    GamePlayer* FindPlayer(const string& id);
    GamePlayer* FindPlayerBySeat(int32 seat);

    MadBomb::RoomInfo   BuildRoomInfo() const;
    MadBomb::PlayerInfo BuildPlayerInfo(const GamePlayer& player) const;

    void ShuffleDeck();
    vector<int32> DealCards(int32 count);

    void BroadcastTo(vector<SendPair>& out, const MadBomb::Envelope& env) const;
    void SendTo(vector<SendPair>& out, SessionPtr session, const MadBomb::Envelope& env) const;

    string    _id;
    string    _code;
    string    _name;
    int32     _maxPlayers;
    RoomPhase _phase = RoomPhase::Waiting;

    vector<GamePlayer> _players;
    GameState          _state;

    vector<int32>    _deck;
    int32            _deckCursor = 0;
    Clock::time_point _turnDeadline{};
};
