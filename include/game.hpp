#ifndef GAME_HPP
#define GAME_HPP

#include <vector>
#include <memory>
#include <string>

#include "game_map.hpp"
#include "player.hpp"
#include "bot_strategy.hpp"

class Game {
public:
    Game(int width, int height, std::unique_ptr<BotStrategy> strategy);
    void run();

private:
    GameMap map_;
    std::vector<std::unique_ptr<Player>> players_;
    std::string message_;
    int turn_   = 0;
    int moves_  = 0;

    bool resolveTileEffects(Player& player);
    void checkCollision(int activeIdx);
    void drawStatus() const;
    void finish(const std::string& reason);
    char peekTile(int x, int y);
};

#endif