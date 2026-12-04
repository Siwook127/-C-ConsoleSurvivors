// 투사체의 좌표, 방향, 피해량 및 활성 상태를 정의한다.

#pragma once
class Projectile {
private:
    int x, y;
    int dx, dy;
    int damage;
    bool active;
public:
    Projectile(int startX, int startY, int dirX, int dirY, int power);
    void Move(int mapWidth, int mapHeight);
    void Deactivate();
    bool IsActive() const;
    int GetX() const;
    int GetY() const;
    int GetDamage() const;
};
