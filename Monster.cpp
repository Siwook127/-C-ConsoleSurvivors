// 종류별 능력치와 표시 문자를 설정하고 플레이어를 추적한다.

#include <iostream>
#include "Monster.h"
#include "Player.h"


// 생성자: 시작 위치와 체력 초기화
Monster::Monster(int startX, int startY, MonsterType type)
    : x(startX), y(startY), hp(30), contactDamage(10), rewardXP(3), moveInterval(5), symbol('S') {
    if (type == MonsterType::Bat) {
        hp=15; contactDamage=6; rewardXP=2; moveInterval=3; symbol='B';
    } else if (type == MonsterType::Zombie) {
        hp=55; contactDamage=18; rewardXP=6; moveInterval=8; symbol='Z';
    }
}

// 플레이어를 향해 한 칸 이동
// 플레이어 좌표를 읽어 추적한다. 이동을 시도하는 주기는 GameManager에서 결정한다.
void Monster::MoveToPlayer(const Player& player) {
    if (x < player.GetX()) {
        ++x;
    }
    else if (x > player.GetX()) {
        --x;
    }
    else if (y < player.GetY()) {
        ++y;
    }
    else if (y > player.GetY()) {
        --y;
    }
}

// 피해량만큼 체력을 줄이되 0 미만이 되지 않도록 처리
void Monster::TakeDamage(int damage) {
    if (damage > 0) {
        hp = (damage >= hp) ? 0 : hp - damage;
    }
}

// 생존 여부 반환
bool Monster::IsAlive() const {
    return hp > 0;
}

// 현재 위치 반환
int Monster::GetX() const {
    return x;
}

int Monster::GetY() const {
    return y;
}
