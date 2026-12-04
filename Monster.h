// enum class로 몬스터 종류를 구분하고 공통 Monster 클래스로 상태를 관리한다.

#pragma once
class Player; // 참조 매개변수 선언에는 전방 선언만 필요하다.
enum class MonsterType { Bat, Skeleton, Zombie };
class Monster {
private:
    int x, y;
    int hp, contactDamage, rewardXP, moveInterval;
    char symbol;
public:
    // 종류 인자를 생략하면 해골을 생성한다. 박쥐와 좀비는 종류를 명시한다.
    Monster(int startX, int startY, MonsterType type = MonsterType::Skeleton);
    int ContactDamage() const { return contactDamage; }
    int RewardXP() const { return rewardXP; }
    int MoveInterval() const { return moveInterval; }
    char Symbol() const { return symbol; }
    void MoveToPlayer(const Player& player);
    void TakeDamage(int damage);
    bool IsAlive() const;
    int GetX() const;
    int GetY() const;
};
