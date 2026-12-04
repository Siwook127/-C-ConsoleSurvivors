// 플레이어와 포인터 배열을 포함하는 게임 관리자. 객체의 수명과 2차원 문자 화면을 관리한다.

#pragma once
#include "Player.h"
#include "Monster.h"
#include "Projectile.h"

class GameManager {
private:
    static constexpr int MAP_WIDTH = 40;
    static constexpr int MAP_HEIGHT = 20;
    static constexpr int MAX_MONSTERS = 60;
    static constexpr int MAX_PROJECTILES = 100;

    Player player;
    // 유효한 포인터를 배열의 앞부분부터 빈칸 없이 저장한다.
    Monster* monsters[MAX_MONSTERS]{};
    Projectile* projectiles[MAX_PROJECTILES]{};
    int monsterCount = 0;
    int projectileCount = 0;
    bool isRunning = true;
    int directionX = 1, directionY = 0;
    int tick = 0;
    int killCount = 0;
    int damageCooldown = 0;
    char screen[MAP_HEIGHT][MAP_WIDTH]{};

    void ProcessInput();
    void Update();
    void ChooseUpgrade();
    void SpawnMonster();
    void FireProjectile();
    void CheckCollisions();
    void RemoveInactiveObjects();
    void Render();
    void DrawMap();
    void DrawHUD();
    void Clear();
public:
    GameManager();
    ~GameManager();
    // 포인터의 중복 소유 및 이중 해제를 막기 위해 복사를 금지한다.
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;
    void Run();
    static void SelfTest();
};
