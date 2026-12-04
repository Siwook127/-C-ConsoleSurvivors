// 투사체를 진행 방향으로 이동시키고 맵을 벗어나면 비활성화한다.

#include "Projectile.h"
Projectile::Projectile(int startX, int startY, int dirX, int dirY, int power)
    : x(startX), y(startY), dx(dirX), dy(dirY),
      damage(power), active(true) {}
void Projectile::Move(int mapWidth, int mapHeight) {
    if (!active) return;
    x += dx;
    y += dy;
    if (x <= 0 || x >= mapWidth - 1 || y <= 0 || y >= mapHeight - 1)
        active = false;
}
void Projectile::Deactivate() { active = false; }
bool Projectile::IsActive() const { return active; }
int Projectile::GetX() const { return x; }
int Projectile::GetY() const { return y; }
int Projectile::GetDamage() const { return damage; }
