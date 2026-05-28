#include "pch.h"
#include "GameRoom.h"
#include "../PacketHandler.h"

GameRoom::GameRoom(string id, string name, int32 maxPlayers)
    : _id(move(id)), _name(move(name)), _maxPlayers(maxPlayers) {
    mt19937 rng(random_device{}());
    uniform_int_distribution<int32> dist(100000, 999999);
    _code = to_string(dist(rng));
}

bool GameRoom::AddPlayer(SessionPtr session, const string& playerId) {
    vector<SendPair> sends;

    {
        WRITE_LOCK;
        if (_phase != RoomPhase::Waiting || IsFull()) return false;
        if (FindPlayer(playerId)) return false;

        GamePlayer newPlayer;
        newPlayer.id      = playerId;
        newPlayer.session = session;
        newPlayer.seat    = static_cast<int32>(_players.size()); // 로비용 임시 순번
        newPlayer.ready   = _players.empty(); // 방장은 자동 레디
        _players.push_back(move(newPlayer));

        MadBomb::Envelope envelope;
        auto* playerJoined = envelope.mutable_s_player_joined();
        playerJoined->mutable_new_player()->CopyFrom(BuildPlayerInfo(_players.back()));
        playerJoined->mutable_room()->CopyFrom(BuildRoomInfo());
        BroadcastTo(sends, envelope);
    }

    for (auto& [sess, envelope] : sends) PacketHandler::Send(sess, envelope);
    LOG_INFO("Room[" << _id << "] joined: " << playerId);
    return true;
}

bool GameRoom::RemovePlayer(const string& playerId) {
    vector<SendPair> sends;

    {
        WRITE_LOCK;
        auto it = find_if(_players.begin(), _players.end(),
            [&](const GamePlayer& player) { return player.id == playerId; });
        if (it == _players.end()) return false;

        int32 leaverSeat = it->seat;
        bool  wasTurn    = (_phase == RoomPhase::InGame &&
                            _state.CurrentSeat() == leaverSeat);
        _players.erase(it);

        if (_phase == RoomPhase::InGame) {
            _state.SetDead(leaverSeat);

            {
                MadBomb::Envelope diedEnvelope;
                auto* playerDied = diedEnvelope.mutable_s_player_died();
                playerDied->set_player_id(playerId);
                playerDied->set_seat(leaverSeat);
                BroadcastTo(sends, diedEnvelope);
            }

            InternalCheckGameOver(sends);

            // 해당 플레이어 턴이었으면 다음 플레이어로 진행
            if (_phase != RoomPhase::Ended && wasTurn && !_players.empty()) {
                int32 newSeat = _state.CurrentSeat();
                _state.Bomb().MoveTo(newSeat);

                MadBomb::Envelope movedEnvelope;
                auto* bombMoved = movedEnvelope.mutable_s_bomb_moved();
                bombMoved->set_from_seat(leaverSeat);
                bombMoved->set_to_seat(newSeat);
                bombMoved->set_fire(_state.Bomb().GetFire());
                bombMoved->set_bomb_state(
                    static_cast<MadBomb::EBombTickState>(_state.Bomb().GetState()));
                BroadcastTo(sends, movedEnvelope);

                InternalStartTurn(sends);
            }
        }

        string newHostId = _players.empty() ? "" : _players.front().id;

        MadBomb::Envelope envelope;
        auto* playerLeft = envelope.mutable_s_player_left();
        playerLeft->set_player_id(playerId);
        playerLeft->set_new_host_id(newHostId);
        playerLeft->mutable_room()->CopyFrom(BuildRoomInfo());
        BroadcastTo(sends, envelope);
    }

    for (auto& [sess, envelope] : sends) PacketHandler::Send(sess, envelope);
    LOG_INFO("Room[" << _id << "] left: " << playerId);
    return true;
}

void GameRoom::ToggleReady(const string& playerId) {
    vector<SendPair> sends;

    {
        WRITE_LOCK;
        auto* player = FindPlayer(playerId);
        if (!player || _phase != RoomPhase::Waiting) return;

        player->ready = !player->ready;

        MadBomb::Envelope envelope;
        auto* playerReady = envelope.mutable_s_player_ready();
        playerReady->set_player_id(playerId);
        playerReady->set_is_ready(player->ready);
        BroadcastTo(sends, envelope);

        InternalTryStart(sends);
    }

    for (auto& [sess, envelope] : sends) PacketHandler::Send(sess, envelope);
}

void GameRoom::HandleCardUse(const string& playerId, int32 cardId) {
    vector<SendPair> sends;

    {
        WRITE_LOCK;
        if (_phase != RoomPhase::InGame) return;

        auto* player = FindPlayer(playerId);
        if (!player || !player->alive) return;
        if (player->seat != _state.CurrentSeat()) return;

        // 카드 정의 먼저 검증
        const CardDef* card = FindCard(cardId);
        if (!card) { LOG_WARN("HandleCardUse: unknown cardId=" << cardId); return; }

        auto& hand = player->hand;
        auto  it   = find(hand.begin(), hand.end(), cardId);
        if (it == hand.end()) return;
        hand.erase(it);

        int32 curSeat   = player->seat;
        bool  blocked   = _state.ConsumeBlockEffects();
        bool  reflect   = false;
        bool  bGameOver = false;

        if (card->effect == CardEffect::Shield) {
            _state.Bomb().AbsorbFire();

            MadBomb::Envelope envelope;
            auto* bombExploded = envelope.mutable_s_bomb_exploded();
            bombExploded->set_seat(curSeat);
            bombExploded->set_player_id(playerId);
            bombExploded->set_damage(0);
            bombExploded->set_remaining_hp(player->hp);
            BroadcastTo(sends, envelope);
        } else {
            int32 fireDamage = _state.Bomb().ConsumeFire();
            if (fireDamage > 0) {
                player->hp = max(0, player->hp - fireDamage);

                MadBomb::Envelope envelope;
                auto* bombExploded = envelope.mutable_s_bomb_exploded();
                bombExploded->set_seat(curSeat);
                bombExploded->set_player_id(playerId);
                bombExploded->set_damage(fireDamage);
                bombExploded->set_remaining_hp(player->hp);
                BroadcastTo(sends, envelope);

                if (player->hp <= 0) {
                    player->alive = false;
                    _state.Bomb().Explode();
                    _state.SetDead(curSeat);

                    MadBomb::Envelope diedEnvelope;
                    auto* playerDied = diedEnvelope.mutable_s_player_died();
                    playerDied->set_player_id(playerId);
                    playerDied->set_seat(curSeat);
                    BroadcastTo(sends, diedEnvelope);

                    InternalCheckGameOver(sends);
                    bGameOver = (_phase == RoomPhase::Ended);
                }
            }
        }

        if (!bGameOver) {
            InternalApplyCard(*player, *card, blocked, reflect, sends);

            {
                MadBomb::Envelope envelope;
                auto* cardUsed = envelope.mutable_s_card_used();
                cardUsed->set_player_id(playerId);
                cardUsed->set_card_id(cardId);
                cardUsed->set_color(ToProtoColor(card->color));
                cardUsed->set_effect(ToProtoEffect(card->effect));
                BroadcastTo(sends, envelope);
            }

            if (_phase == RoomPhase::InGame) {
                _state.AdvanceTurn(reflect);
                int32 newSeat = _state.CurrentSeat();
                _state.Bomb().MoveTo(newSeat);

                MadBomb::Envelope movedEnvelope;
                auto* bombMoved = movedEnvelope.mutable_s_bomb_moved();
                bombMoved->set_from_seat(curSeat);
                bombMoved->set_to_seat(newSeat);
                bombMoved->set_fire(_state.Bomb().GetFire());
                bombMoved->set_bomb_state(
                    static_cast<MadBomb::EBombTickState>(_state.Bomb().GetState()));
                BroadcastTo(sends, movedEnvelope);

                InternalStartTurn(sends);
            }
        }
    }

    for (auto& [sess, envelope] : sends) PacketHandler::Send(sess, envelope);
}

void GameRoom::InternalTryStart(vector<SendPair>& out) {
    if (_phase != RoomPhase::Waiting) return;
    if (static_cast<int32>(_players.size()) < MIN_ROOM_PLAYERS) return;
    for (auto& player : _players) if (!player.ready) return;

    for (int32 i = 0; i < static_cast<int32>(_players.size()); i++)
        _players[i].seat = i;

    vector<int32> seatOrder;
    for (auto& player : _players) seatOrder.push_back(player.seat);
    {
        mt19937 rng(random_device{}());
        rotate(seatOrder.begin(),
               seatOrder.begin() + static_cast<int32>(rng() % seatOrder.size()),
               seatOrder.end());
    }

    _state.Init(seatOrder);
    _phase = RoomPhase::InGame;
    ShuffleDeck();

    LOG_INFO("Room[" << _id << "] game start, first seat=" << seatOrder[0]);

    MadBomb::Envelope startEnvelope;
    auto* gameStart = startEnvelope.mutable_s_game_start();
    gameStart->set_first_seat(seatOrder[0]);
    for (auto& player : _players) gameStart->add_players()->CopyFrom(BuildPlayerInfo(player));
    BroadcastTo(out, startEnvelope);

    InternalStartTurn(out);
}

void GameRoom::InternalStartTurn(vector<SendPair>& out) {
    int32 seat   = _state.CurrentSeat();
    auto* player = FindPlayerBySeat(seat);
    if (!player) return;

    int32 cardCount  = _state.ConsumeDealLess() ? 2 : 3;
    player->hand = DealCards(cardCount);
    _turnDeadline = Clock::now() + std::chrono::seconds(TURN_TIMEOUT_SEC);

    MadBomb::Envelope envelope;
    auto* turnStart = envelope.mutable_s_turn_start();
    turnStart->set_player_id(player->id);
    turnStart->set_seat(seat);
    turnStart->set_round(_state.Round());
    turnStart->set_bomb_fire(_state.Bomb().GetFire());
    for (int32 cardId : player->hand) turnStart->add_card_ids(cardId);

    SendTo(out, player->session, envelope);
}

void GameRoom::InternalApplyCard(GamePlayer& /*player*/, const CardDef& card,
                                  bool blocked, bool& outReflect,
                                  vector<SendPair>& /*out*/) {
    if (blocked) return;

    switch (card.effect) {
        case CardEffect::Attack:
            _state.Bomb().AddFire(card.value);
            break;
        case CardEffect::Shield:
            break;
        case CardEffect::Reflect:
            outReflect = true;
            break;
        case CardEffect::JumpTurn:
            _state.SetJumpTurn(true);
            break;
        case CardEffect::InverseOrder:
            _state.SetInverseOrder(!_state.IsInverseOrder());
            break;
        case CardEffect::BlockEffects:
            _state.SetBlockEffects(true);
            break;
        case CardEffect::DealLess:
            _state.SetDealLess(true);
            break;
    }
}

void GameRoom::InternalCheckGameOver(vector<SendPair>& out) {
    if (_state.AliveCount() > 1) return;

    _phase = RoomPhase::Ended;

    string winnerId;
    for (auto& player : _players)
        if (player.alive) { winnerId = player.id; break; }

    LOG_INFO("Room[" << _id << "] game over. winner=" << winnerId);

    MadBomb::Envelope envelope;
    auto* gameOver = envelope.mutable_s_game_over();
    gameOver->set_winner_id(winnerId);
    for (auto& player : _players) {
        auto* result = gameOver->add_results();
        result->set_player_id(player.id);
        result->set_is_winner(player.id == winnerId);
        result->set_final_hp(player.hp);
    }
    BroadcastTo(out, envelope);
}

GamePlayer* GameRoom::FindPlayer(const string& id) {
    for (auto& player : _players) if (player.id == id) return &player;
    return nullptr;
}

GamePlayer* GameRoom::FindPlayerBySeat(int32 seat) {
    for (auto& player : _players) if (player.seat == seat) return &player;
    return nullptr;
}

MadBomb::RoomInfo GameRoom::BuildRoomInfo() const {
    MadBomb::RoomInfo info;
    info.set_room_id(_id);
    info.set_room_code(_code);
    info.set_room_name(_name);
    info.set_max_players(_maxPlayers);
    info.set_state(static_cast<MadBomb::RoomState>(
        _phase == RoomPhase::Waiting ? 0 :
        _phase == RoomPhase::InGame  ? 1 : 2));
    if (!_players.empty()) info.set_host_id(_players.front().id);
    for (auto& player : _players) info.add_players()->CopyFrom(BuildPlayerInfo(player));
    return info;
}

MadBomb::PlayerInfo GameRoom::BuildPlayerInfo(const GamePlayer& player) const {
    MadBomb::PlayerInfo info;
    info.set_player_id(player.id);
    info.set_seat(player.seat);
    info.set_is_ready(player.ready);
    info.set_hp(player.hp);
    info.set_is_alive(player.alive);
    return info;
}

void GameRoom::ShuffleDeck() {
    _deck.clear();
    for (int32 i = 0; i < 4; i++)
        for (const auto& cardDef : CARD_TABLE)
            _deck.push_back(cardDef.id);

    mt19937 rng(random_device{}());
    shuffle(_deck.begin(), _deck.end(), rng);
    _deckCursor = 0;
}

vector<int32> GameRoom::DealCards(int32 count) {
    vector<int32> result;
    for (int32 i = 0; i < count; i++) {
        if (_deckCursor >= static_cast<int32>(_deck.size()))
            ShuffleDeck();
        result.push_back(_deck[_deckCursor++]);
    }
    return result;
}

void GameRoom::BroadcastTo(vector<SendPair>& out, const MadBomb::Envelope& envelope) const {
    for (const auto& player : _players)
        if (player.session) out.emplace_back(player.session, envelope);
}

void GameRoom::SendTo(vector<SendPair>& out, SessionPtr session,
                       const MadBomb::Envelope& envelope) const {
    if (session) out.emplace_back(move(session), envelope);
}

void GameRoom::TickTurnTimer() {
    if (_phase != RoomPhase::InGame) return;
    if (Clock::now() < _turnDeadline) return;

    vector<SendPair> sends;
    {
        WRITE_LOCK;
        if (_phase != RoomPhase::InGame) return;
        if (Clock::now() < _turnDeadline) return;

        int32 curSeat = _state.CurrentSeat();
        LOG_WARN("Room[" << _id << "] turn timeout, seat=" << curSeat << " — auto-pass");

        // 타임아웃: 피해 없이 폭탄을 다음 플레이어로 넘김
        _state.AdvanceTurn();
        int32 newSeat = _state.CurrentSeat();
        _state.Bomb().MoveTo(newSeat);

        MadBomb::Envelope movedEnvelope;
        auto* bombMoved = movedEnvelope.mutable_s_bomb_moved();
        bombMoved->set_from_seat(curSeat);
        bombMoved->set_to_seat(newSeat);
        bombMoved->set_fire(_state.Bomb().GetFire());
        bombMoved->set_bomb_state(
            static_cast<MadBomb::EBombTickState>(_state.Bomb().GetState()));
        BroadcastTo(sends, movedEnvelope);

        InternalStartTurn(sends);
    }
    for (auto& [sess, envelope] : sends) PacketHandler::Send(sess, envelope);
}
