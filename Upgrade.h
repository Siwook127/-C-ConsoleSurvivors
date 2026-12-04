// 강화 종류와 수치를 구조체에 저장하고 Player 참조를 통해 원본 능력치를 변경한다.

#pragma once
#include "Player.h"
struct Upgrade {
    enum Kind { Power, Vitality, Haste };
    const char* name;
    Kind type;
    int amount;
    // 참조를 사용해 플레이어를 복사하지 않고 공격력·체력·속도 중 하나를 강화한다.
    void ApplyTo(Player& p) const {
        if (type == Power) p.BoostAttack(amount);
        else if (type == Vitality) p.BoostHP(amount);
        else p.BoostSpeed(amount);
    }
};
