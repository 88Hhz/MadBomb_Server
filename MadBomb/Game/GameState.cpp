#include "pch.h"
#include "GameState.h"

void GameState::Init(const vector<int32_t>& seatOrder) {
    _alive         = seatOrder;
    _curIdx        = 0;
    _round         = 1;
    _inverseOrder  = false;
    _jumpTurn      = false;
    _blockEffects  = false;
    _dealLess      = false;
    _bomb          = BombFSM{};

    if (!_alive.empty())
        _bomb.Reset(_alive[0]);
}

int32_t GameState::CurrentSeat() const {
    if (_alive.empty()) return -1;
    return _alive[_curIdx];
}

void GameState::SetDead(int32_t seat) {
    auto it = find(_alive.begin(), _alive.end(), seat);
    if (it == _alive.end()) return;

    int32_t removedIdx = static_cast<int32_t>(it - _alive.begin());
    _alive.erase(it);

    if (_alive.empty()) return;

    if (removedIdx < _curIdx) _curIdx--;
    _curIdx = _curIdx % static_cast<int32_t>(_alive.size());
}

void GameState::AdvanceTurn(bool reflect) {
    int32_t n = static_cast<int32_t>(_alive.size());
    if (n <= 1) return;

    bool    backward = _inverseOrder ^ reflect;
    int32_t dir      = backward ? -1 : 1;
    int32_t steps    = ConsumeJumpTurn() ? 2 : 1;

    _curIdx = ((_curIdx + dir * steps) % n + n) % n;
    _round++;
}
