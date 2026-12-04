// iostream과 string으로 ASCII 타이틀 및 메뉴 입력을 처리하고, 게임을 시작할 때 GameManager를 생성한다.

#include "GameManager.h"
#include <iostream>
#include <string>
int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--self-test") {
        GameManager::SelfTest();
        return 0;
    }
    for (std::string input;;) {
        std::cout << R"(
+--------------------------------------+
|       *       .----.         *       |
|              /      \                |
|      ^       \      /        ^       |
|     /_\       '----'        /_\      |
|    _| |_        ^          _| |_     |
|   |_____|______/ _\_______|_____|    |
|                                      |
|          CONSOLE SURVIVORS           |
|                                      |
+--------------------------------------+
|      1 Start   2 Help   3 Exit       |
+--------------------------------------+
Select > )";
        if (!std::getline(std::cin,input) || input=="3") break;
        if (input=="1") { GameManager game; game.Run(); }
        else if (input=="2") {
            std::cout << "\n@ You | B Bat | S Skeleton | Z Zombie | * Shot | # Wall\n"
                      << "Auto-fire follows your last direction. Defeat enemies for XP.\n";
#if defined(_WIN32)
            std::cout << "Hold WASD to move; Q returns to title. Survive about 60 seconds.\n";
#else
            std::cout << "WASD + Enter: move; . + Enter: wait; Q + Enter: title. Survive 600 turns.\n";
#endif
            std::cout << "Press Enter to return. ";
            if (!std::getline(std::cin,input)) break;
        } else std::cout << "Choose 1, 2 or 3.\n";
    }
}
