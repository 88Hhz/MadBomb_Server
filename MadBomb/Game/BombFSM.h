#pragma once
#include <cstdint>

enum class BombState : uint8_t { Normal, Ticking, Exploded };

class BombFSM {
public:
    BombState GetState()  const { return _state; }
    int32_t   GetSeat()   const { return _seat; }
    int32_t   GetFire()   const { return _fire; }

    void MoveTo(int32_t seat) {
        _seat  = seat;
        _state = (_fire > 0) ? BombState::Ticking : BombState::Normal;
    }

    void AddFire(int32_t dmg) {
        _fire += dmg;
        _state = BombState::Ticking;
    }

    int32_t ConsumeFire() {
        int32_t v = _fire;
        _fire  = 0;
        _state = BombState::Normal;
        return v;
    }

    void AbsorbFire() {
        _fire  = 0;
        _state = BombState::Normal;
    }

    void Explode() { _state = BombState::Exploded; }

    void Reset(int32_t seat) {
        _seat  = seat;
        _fire  = 0;
        _state = BombState::Normal;
    }

private:
    BombState _state = BombState::Normal;
    int32_t   _seat  = 0;
    int32_t   _fire  = 0;
};
