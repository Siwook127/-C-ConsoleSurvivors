// 좌표·체력·공격력·경험치를 캡슐화하고 이동 및 강화 인터페이스를 제공한다.

#pragma once

class Player {
private:
    int x, y;
    int hp;
    int maxHP=100, level=1, xp=0, speed=1;
    int attackPower;
public:
    Player(int startX = 20, int startY = 10);
    void Move(int dx, int dy, int mapWidth, int mapHeight);
    void TakeDamage(int damage);
    int GetX() const;
    int GetY() const;
    int GetHP() const;
    int GetAttackPower() const;
    int MaxHP() const { return maxHP; }
    int Level() const { return level; }
    int XP() const { return xp; }
    // 레벨 1에서 4 XP가 필요하며 이후 레벨당 3씩 증가한다.
    int NeededXP() const { return 4 + 3 * (level - 1); }
    int Speed() const { return speed; }
    void GainXP(int amount) { xp += amount; }
    // 현재 레벨의 필요량만 차감하므로 초과 경험치는 다음 레벨에 남는다.
    bool LevelUp() { if (xp < NeededXP()) return false; xp -= NeededXP(); ++level; return true; }
    void BoostAttack(int n) { attackPower += n; }
    void BoostHP(int n) { maxHP += n; hp += n; }
    void BoostSpeed(int n) { speed += n; }
    bool IsAlive() const;
};
