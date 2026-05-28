#pragma once
#include <cstdint>

enum class CardColor  : uint8_t { Red, Blue, Yellow, Purple };
enum class CardEffect : uint8_t { Attack, Shield, Reflect, JumpTurn, InverseOrder, BlockEffects, DealLess };

struct CardDef {
    int32_t    id;
    CardColor  color;
    CardEffect effect;
    int32_t    value;
    const char* name;
};

constexpr CardDef CARD_TABLE[] = {
    { 101, CardColor::Red,    CardEffect::Attack,       1, "Flame-1" },
    { 102, CardColor::Red,    CardEffect::Attack,       2, "Flame-2" },
    { 103, CardColor::Red,    CardEffect::Attack,       3, "Flame-3" },
    { 201, CardColor::Blue,   CardEffect::Shield,       0, "Shield"  },
    { 202, CardColor::Blue,   CardEffect::Reflect,      0, "Reflect" },
    { 301, CardColor::Yellow, CardEffect::JumpTurn,     0, "Skip"    },
    { 302, CardColor::Yellow, CardEffect::InverseOrder, 0, "Reverse" },
    { 401, CardColor::Purple, CardEffect::BlockEffects, 0, "Nullify" },
    { 402, CardColor::Purple, CardEffect::DealLess,     0, "Shrink"  },
};

constexpr int32_t CARD_TABLE_SIZE = static_cast<int32_t>(sizeof(CARD_TABLE) / sizeof(CARD_TABLE[0]));

inline const CardDef* FindCard(int32_t id) {
    for (const auto& c : CARD_TABLE)
        if (c.id == id) return &c;
    return nullptr;
}

inline MadBomb::CardColor ToProtoColor(CardColor c) {
    switch (c) {
        case CardColor::Red:    return MadBomb::RED;
        case CardColor::Blue:   return MadBomb::BLUE;
        case CardColor::Yellow: return MadBomb::YELLOW;
        case CardColor::Purple: return MadBomb::PURPLE;
    }
    return MadBomb::RED;
}

inline MadBomb::CardEffectType ToProtoEffect(CardEffect e) {
    switch (e) {
        case CardEffect::Attack:       return MadBomb::ATTACK;
        case CardEffect::Shield:       return MadBomb::SHIELD;
        case CardEffect::Reflect:      return MadBomb::REFLECT;
        case CardEffect::JumpTurn:     return MadBomb::JUMP_TURN;
        case CardEffect::InverseOrder: return MadBomb::INVERSE_ORDER;
        case CardEffect::BlockEffects: return MadBomb::BLOCK_EFFECTS;
        case CardEffect::DealLess:     return MadBomb::DEAL_LESS;
    }
    return MadBomb::ATTACK;
}
