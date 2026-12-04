// 게임 루프, 실시간 입력, 웨이브, 자동 공격, 충돌과 화면 출력의 실행 순서를 관리한다.

#include "GameManager.h"
#include "Upgrade.h"
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <ctime>
#include <cassert>
#if defined(_WIN32)
#define NOMINMAX
#include <Windows.h>
#include <conio.h>
#endif

namespace {
// 상수 배열에 웨이브별 생성 간격, 수량, 종류 확률을 저장한다.
struct Wave { int interval, count, batPercent, zombiePercent; };
constexpr Wave waves[] = {{20,1,30,0},{16,1,45,15},{14,2,35,25},{12,3,30,35}};
constexpr int WaveIndex(int tick) { return tick >= 450 ? 3 : tick / 150; }
constexpr MonsterType PickType(const Wave& w, int roll) {
    return roll < w.batPercent ? MonsterType::Bat :
           roll >= 100 - w.zombiePercent ? MonsterType::Zombie : MonsterType::Skeleton;
}
}

GameManager::GameManager() : player(MAP_WIDTH / 2, MAP_HEIGHT / 2) {}
GameManager::~GameManager() { Clear(); }

// Windows에서는 시간 간격으로 루프를 진행하고, 다른 환경에서는 턴제 입력을 사용한다.
void GameManager::Run() {
#if defined(_WIN32)
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO oldCursor{};
    bool cursorSaved = GetConsoleCursorInfo(output, &oldCursor) != 0;
    if (cursorSaved) {
        CONSOLE_CURSOR_INFO hidden = oldCursor;
        hidden.bVisible = FALSE;
        SetConsoleCursorInfo(output, &hidden);
    }
    // 최초 한 번 지우고, 이후에는 커서만 왼쪽 위로 옮겨 출력한다.
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (GetConsoleScreenBufferInfo(output, &info)) {
        DWORD written;
        DWORD size = static_cast<DWORD>(info.dwSize.X) * info.dwSize.Y;
        FillConsoleOutputCharacterA(output, ' ', size, COORD{0, 0}, &written);
    }
#else
    std::srand(static_cast<unsigned>(std::time(nullptr)));
#endif
    SpawnMonster();
    Render();
    while (isRunning) {
#if defined(_WIN32)
        auto frameStart = std::chrono::steady_clock::now();
#endif
        ProcessInput();
        if (!isRunning) break;
        Update();
        if (player.IsAlive() && tick < 600) ChooseUpgrade();
        if (!isRunning || tick >= 600) break;
        Render();
        // 목표 갱신 주기는 100ms. 실제 속도는 실행 환경에 따라 달라진다.
#if defined(_WIN32)
        std::this_thread::sleep_until(frameStart + std::chrono::milliseconds(100));
#endif
    }
#if defined(_WIN32)
    if (cursorSaved) SetConsoleCursorInfo(output, &oldCursor);
    SetConsoleCursorPosition(output, COORD{0, MAP_HEIGHT+5});
#endif
    std::cout << "\n" << (!player.IsAlive() ? "GAME OVER" : tick >= 600 ? "VICTORY" : "Back to title")
              << " Kills: " << killCount << "\n";
    Clear();
}

// 이동 입력을 처리하고 마지막 이동 방향을 자동 발사에 사용한다.
void GameManager::ProcessInput() {
#if defined(_WIN32)
    int dx = 0, dy = 0;
    // 한 프레임에 한 칸만 이동한다. 대각선 이동은 사용하지 않는다.
    if (GetAsyncKeyState('Q') & 0x8000) { isRunning = false; return; }
    if (GetAsyncKeyState('W') & 0x8000) dy = -1;
    else if (GetAsyncKeyState('S') & 0x8000) dy = 1;
    else if (GetAsyncKeyState('A') & 0x8000) dx = -1;
    else if (GetAsyncKeyState('D') & 0x8000) dx = 1;
    if (dx != 0 || dy != 0) {
        directionX = dx;
        directionY = dy;
        for (int i=0; i<player.Speed(); ++i) player.Move(dx, dy, MAP_WIDTH, MAP_HEIGHT);
    }
    // 종료 후 입력 문자가 한꺼번에 남지 않도록 비운다.
    while (_kbhit()) _getch();
#else
    for (std::string s;;) {
        std::cout << "> ";
        if (!std::getline(std::cin,s) || s=="q" || s=="Q") { isRunning=false; return; }
        int dx=0,dy=0;
        if(s=="w" || s=="W") dy=-1;
        else if(s=="a" || s=="A") dx=-1;
        else if(s=="s" || s=="S") dy=1;
        else if(s=="d" || s=="D") dx=1;
        else if(s!=".") { std::cout << "W/A/S/D, . or Q\n"; continue; }
        if(dx || dy) {
            directionX=dx; directionY=dy;
            for(int i=0;i<player.Speed();++i) player.Move(dx,dy,MAP_WIDTH,MAP_HEIGHT);
        }
        return;
    }
#endif
}

// 한 틱마다 생성·발사·이동을 처리하고 각 이동 단계에서 충돌을 확인한다.
void GameManager::Update() {
    ++tick;
    if (damageCooldown > 0) --damageCooldown;
    const auto& wave = waves[WaveIndex(tick)];
    if (tick < 600 && (tick % 150) % wave.interval == 0)
        for (int i = 0; i < wave.count; ++i) SpawnMonster();
    if (tick % 3 == 0) FireProjectile(); // 약 0.3초마다 자동 공격

    // 이동 전 겹침도 검사하여 같은 칸의 대상을 놓치지 않는다.
    CheckCollisions();
    RemoveInactiveObjects();
    if (!player.IsAlive()) { isRunning = false; return; }

    for (int i = 0; i < projectileCount; ++i)
        projectiles[i]->Move(MAP_WIDTH, MAP_HEIGHT);
    CheckCollisions();
    RemoveInactiveObjects();

    for (int i = 0; i < monsterCount; ++i)
        if (tick % monsters[i]->MoveInterval() == 0) monsters[i]->MoveToPlayer(player);
    CheckCollisions();
    RemoveInactiveObjects();
    if (!player.IsAlive()) isRunning = false;
}

// 맵 가장자리 좌표와 몬스터 종류를 정하고 new로 생성한다.
void GameManager::SpawnMonster() {
    if (monsterCount >= MAX_MONSTERS) return;
    int x, y;
    // 맵 안쪽 가장자리 네 곳 중 한 곳에서 생성한다.
    switch (std::rand() % 4) {
    case 0: x = 1; y = 1 + std::rand() % (MAP_HEIGHT - 2); break;
    case 1: x = MAP_WIDTH - 2; y = 1 + std::rand() % (MAP_HEIGHT - 2); break;
    case 2: x = 1 + std::rand() % (MAP_WIDTH - 2); y = 1; break;
    default: x = 1 + std::rand() % (MAP_WIDTH - 2); y = MAP_HEIGHT - 2;
    }
    if (x == player.GetX() && y == player.GetY()) return;
    for (int i = 0; i < monsterCount; ++i)
        if (monsters[i]->GetX() == x && monsters[i]->GetY() == y) return;
    monsters[monsterCount++] = new Monster(x, y, PickType(waves[WaveIndex(tick)], std::rand() % 100));
}

// 마지막 이동 방향과 현재 공격력으로 투사체를 생성한다.
void GameManager::FireProjectile() {
    if (projectileCount >= MAX_PROJECTILES) return;
    // 마지막 이동 방향으로 발사한다. 시작 방향은 오른쪽이다.
    projectiles[projectileCount++] = new Projectile(
        player.GetX(), player.GetY(), directionX, directionY,
        player.GetAttackPower());
}

// 격자 좌표가 일치하면 피해를 적용한다. 접촉 피해에는 재적용 대기 시간이 있다.
void GameManager::CheckCollisions() {
    for (int i = 0; i < projectileCount; ++i) {
        if (!projectiles[i]->IsActive()) continue;
        for (int j = 0; j < monsterCount; ++j) {
            if (!monsters[j]->IsAlive()) continue;
            if (projectiles[i]->GetX() == monsters[j]->GetX() &&
                projectiles[i]->GetY() == monsters[j]->GetY()) {
                monsters[j]->TakeDamage(projectiles[i]->GetDamage());
                projectiles[i]->Deactivate(); // 한 발은 한 몬스터만 공격
                break;
            }
        }
    }
    // 접촉 피해 후 약 1초간 무적: 매 프레임 체력이 깎이는 현상 방지
    if (damageCooldown == 0) {
        for (int i = 0; i < monsterCount; ++i) {
            if (monsters[i]->IsAlive() &&
                monsters[i]->GetX() == player.GetX() &&
                monsters[i]->GetY() == player.GetY()) {
                player.TakeDamage(monsters[i]->ContactDamage());
                damageCooldown = 10;
                break;
            }
        }
    }
}

// 처치 보상을 지급하고 delete로 해제한 뒤 배열의 마지막 원소를 빈칸에 옮긴다.
void GameManager::RemoveInactiveObjects() {
    int i = 0;
    while (i < monsterCount) {
        if (!monsters[i]->IsAlive()) {
            player.GainXP(monsters[i]->RewardXP());
            delete monsters[i];
            --monsterCount;
            monsters[i] = monsters[monsterCount];
            monsters[monsterCount] = nullptr;
            ++killCount;
            // 마지막 객체를 옮겼으므로 같은 인덱스를 다시 검사한다.
        } else ++i;
    }
    i = 0;
    while (i < projectileCount) {
        if (!projectiles[i]->IsActive()) {
            delete projectiles[i];
            --projectileCount;
            projectiles[i] = projectiles[projectileCount];
            projectiles[projectileCount] = nullptr;
        } else ++i;
    }
}

// 레벨업 시 전투 진행을 멈추고 선택한 강화를 적용한다.
void GameManager::ChooseUpgrade() {
    const Upgrade choices[]={{"Attack +10",Upgrade::Power,10},
        {"Maximum and current HP +25",Upgrade::Vitality,25},
        {"Move one extra cell (max 3)",Upgrade::Haste,1}};
    while(player.LevelUp()) {
#if defined(_WIN32)
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), COORD{0, MAP_HEIGHT+5});
#endif
        std::cout << "\nLEVEL " << player.Level() << " - PAUSED\n";
        for(int i=0;i<3;++i) std::cout << i+1 << ". " << choices[i].name << '\n';
        for(std::string s;;) {
            std::cout << "Select 1-3 (Q: title) > ";
            if(!std::getline(std::cin,s) || s=="q" || s=="Q") { isRunning=false; return; }
            if(s=="3" && player.Speed()>=3) { std::cout << "Speed is already at maximum.\n"; continue; }
            if(s=="1" || s=="2" || s=="3") { choices[s[0]-'1'].ApplyTo(player); break; }
        }
#if defined(_WIN32)
        std::system("cls");
#endif
    }
}

// 2차원 문자 배열에 객체를 배치해 맵을 그린다.
void GameManager::DrawMap() {
    for (int y = 0; y < MAP_HEIGHT; ++y)
        for (int x = 0; x < MAP_WIDTH; ++x)
            screen[y][x] = (x == 0 || x == MAP_WIDTH - 1 ||
                            y == 0 || y == MAP_HEIGHT - 1) ? '#' : '.';
    for (int i = 0; i < projectileCount; ++i)
        screen[projectiles[i]->GetY()][projectiles[i]->GetX()] = '*';
    for (int i = 0; i < monsterCount; ++i)
        screen[monsters[i]->GetY()][monsters[i]->GetX()] = monsters[i]->Symbol();
    screen[player.GetY()][player.GetX()] = '@';
}

// 체력과 레벨, 경험치 및 웨이브 진행 상태를 표시한다.
void GameManager::DrawHUD() {
    std::ostringstream line;
    line << "HP: " << player.GetHP() << "/" << player.MaxHP() << " | Kills: " << killCount << " | LV " << player.Level() << " XP " << player.XP() << "/" << player.NeededXP();
    std::string text = line.str();
    std::cout << text << std::string(text.size() < 60 ? 60 - text.size() : 0, ' ') << '\n';
    line.str(""); line.clear();
    line << "Monsters: " << monsterCount << " | Shots: " << projectileCount << " | Progress: " << tick << "/600 | Wave " << WaveIndex(tick)+1 << "/4";
    text = line.str();
    std::cout << text << std::string(text.size() < 60 ? 60 - text.size() : 0, ' ') << '\n';
}

void GameManager::Render() {
#if defined(_WIN32)
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), COORD{0, 0});
#endif
    std::cout << "CONSOLE SURVIVORS                                           \n";
    DrawHUD();
    DrawMap();
    for (int y = 0; y < MAP_HEIGHT; ++y) {
        for (int x = 0; x < MAP_WIDTH; ++x) std::cout << screen[y][x];
        std::cout << "                    \n";
    }
    std::cout << "WASD: Move | Q: Title | Auto fire: last direction     \n";
    std::cout.flush();
}

// 종료 또는 재시작 시 배열에 남은 동적 객체를 해제한다.
void GameManager::Clear() {
    for (int i = 0; i < monsterCount; ++i) {
        delete monsters[i]; monsters[i] = nullptr;
    }
    for (int i = 0; i < projectileCount; ++i) {
        delete projectiles[i]; projectiles[i] = nullptr;
    }
    monsterCount = 0;
    projectileCount = 0;
}

// assert로 전투와 성장 등 핵심 로직의 기대 결과를 검사한다.
void GameManager::SelfTest() {
    Player p(1, 1);
    p.Move(-1, 0, 40, 20); assert(p.GetX() == 1);
    p.Move(1, 0, 40, 20); assert(p.GetX() == 2);
    p.TakeDamage(200); assert(!p.IsAlive());
    Monster m(1, 3); Player target(3, 3);
    m.MoveToPlayer(target); assert(m.GetX() == 2);
    m.TakeDamage(30); assert(!m.IsAlive());
    Projectile shot(38, 1, 1, 0, 10);
    shot.Move(40, 20); assert(!shot.IsActive());
    GameManager g;
    g.monsters[g.monsterCount++] = new Monster(22, 10);
    g.projectiles[g.projectileCount++] = new Projectile(22, 10, 1, 0, 30);
    g.CheckCollisions(); g.RemoveInactiveObjects();
    assert(g.monsterCount == 0 && g.projectileCount == 0 && g.killCount == 1);
    g.monsters[g.monsterCount++] = new Monster(20, 10);
    g.CheckCollisions(); assert(g.player.GetHP() == 90);
    g.CheckCollisions(); assert(g.player.GetHP() == 90);
    // 이동된 마지막 원소도 검사하는지 확인
    g.monsters[g.monsterCount++] = new Monster(1, 1);
    g.monsters[0]->TakeDamage(30); g.monsters[1]->TakeDamage(30);
    g.RemoveInactiveObjects(); assert(g.monsterCount == 0);
    for (int i = 0; i < 500; ++i) {
        g.SpawnMonster(); g.FireProjectile(); g.Update();
    }
    assert(WaveIndex(149)==0 && WaveIndex(150)==1 && WaveIndex(300)==2 && WaveIndex(450)==3);
    assert(PickType(waves[0],99)==MonsterType::Skeleton && PickType(waves[1],85)==MonsterType::Zombie);
    for(int i=1;i<4;++i) {
        assert(waves[i].interval < waves[i-1].interval && waves[i].count >= waves[i-1].count);
        assert(waves[i].zombiePercent > waves[i-1].zombiePercent);
    }
    Player growth;
    growth.GainXP(2); assert(!growth.LevelUp());
    growth.GainXP(3); assert(growth.LevelUp() && growth.Level()==2 && growth.XP()==1 && growth.NeededXP()==7);
    growth.GainXP(6); assert(growth.LevelUp() && growth.Level()==3 && growth.XP()==0 && growth.NeededXP()==10);
    const MonsterType types[] = {MonsterType::Bat, MonsterType::Skeleton, MonsterType::Zombie};
    const int baseHits[] = {2,3,6}, boostedHits[] = {1,2,3};
    for(int i=0;i<3;++i) {
        for(int damage : {10,20}) {
            Monster enemy(1,1,types[i]); int hits=0;
            while(enemy.IsAlive() && hits<10) { enemy.TakeDamage(damage); ++hits; }
            assert(hits==(damage==10 ? baseHits[i] : boostedHits[i]));
        }
    }
    Upgrade{"",Upgrade::Power,10}.ApplyTo(growth);
    Upgrade{"",Upgrade::Vitality,25}.ApplyTo(growth);
    Upgrade{"",Upgrade::Haste,1}.ApplyTo(growth);
    assert(growth.GetAttackPower()==20 && growth.MaxHP()==125 && growth.GetHP()==125 && growth.Speed()==2);
    g.Clear(); g.Clear();
    assert(g.monsterCount == 0 && g.projectileCount == 0);
    std::cout << "All core logic tests passed.\n";
}
