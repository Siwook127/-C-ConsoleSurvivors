// 맵 경계를 고려한 이동과 피해 처리를 구현한다.

#include <iostream>
#include "Player.h"

// 생성자: 시작 위치, 체력, 공격력 초기화
Player::Player(int startX, int startY)
    : x(startX), y(startY),
    hp(100), attackPower(10) {
}

// 맵 내부에서만 이동
void Player::Move(int dx, int dy, int mapWidth, int mapHeight) {
    int nextX = x + dx;
    int nextY = y + dy;

    if (nextX > 0 && nextX < mapWidth - 1 &&
        nextY > 0 && nextY < mapHeight - 1) {
        x = nextX;
        y = nextY;
    }
}

// 피해 처리: 체력이 0 미만으로 내려가지 않도록 제한
void Player::TakeDamage(int damage) {
    if (damage > 0) {
        hp = (damage >= hp) ? 0 : hp - damage;
    }
}

int Player::GetX() const {
    return x;
}

int Player::GetY() const {
    return y;
}

int Player::GetHP() const {
    return hp;
}

int Player::GetAttackPower() const {
    return attackPower;
}

bool Player::IsAlive() const {
    return hp > 0;
}
