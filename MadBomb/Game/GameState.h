#pragma once
#include "BombFSM.h"
#include <vector>
#include <cstdint>
#include <algorithm>

class GameState {
public:
    void Init(const std::vector<int32_t>& seatOrder);

    int32_t  CurrentSeat()  const;
    int32_t  Round()        const { return _round; }
    int32_t  AliveCount()   const { return static_cast<int32_t>(_alive.size()); }
    BombFSM& Bomb()               { return _bomb; }

    void SetDead(int32_t seat);
    void AdvanceTurn(bool reflect = false);

    void SetInverseOrder(bool v) { _inverseOrder = v; }
    void SetJumpTurn(bool v)     { _jumpTurn     = v; }
    void SetBlockEffects(bool v) { _blockEffects = v; }
    void SetDealLess(bool v)     { _dealLess     = v; }

    bool IsInverseOrder() const { return _inverseOrder; }

    bool ConsumeJumpTurn()     { bool v = _jumpTurn;     _jumpTurn     = false; return v; }
    bool ConsumeBlockEffects() { bool v = _blockEffects; _blockEffects = false; return v; }
    bool ConsumeDealLess()     { bool v = _dealLess;     _dealLess     = false; return v; }

private:
    vector<int32_t> _alive;
    int32_t              _curIdx  = 0;
    int32_t              _round   = 1;
    BombFSM              _bomb;

    bool _inverseOrder = false;
    bool _jumpTurn     = false;
    bool _blockEffects = false;
    bool _dealLess     = false;
};
