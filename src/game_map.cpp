#include "game_map.hpp"
#include "player.hpp"
#include "random.hpp"

#include <iostream>
#include <queue>
#include <algorithm>

GameMap::GameMap(int w, int h) : width_(w), height_(h) {
    tiles_.resize(height_);
    for (int y = 0; y < height_; ++y) {
        tiles_[y].resize(width_);
    }
    clearToSand();
}

void GameMap::clearToSand() {
    for (int y = 0; y < height_; ++y)
        for (int x = 0; x < width_; ++x)
            tiles_[y][x] = std::make_unique<Sand>();
}

bool GameMap::inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width_ && y < height_;
}

bool GameMap::isCorner(int x, int y) const {
    return (x == 1 && y == 1) || (x == width_ - 2 && y == height_ - 2);
}

bool GameMap::isPassable(int x, int y) const {
    return inBounds(x, y) && tiles_[y][x]->isPassable();
}

Tile* GameMap::getTile(int x, int y) {
    return inBounds(x, y) ? tiles_[y][x].get() : nullptr;
}

const Tile* GameMap::getTile(int x, int y) const {
    return inBounds(x, y) ? tiles_[y][x].get() : nullptr;
}

void GameMap::setTile(int x, int y, std::unique_ptr<Tile> tile) {
    if (!inBounds(x, y) || !tile) return;
    if (tiles_[y][x]->isRevealed()) tile->reveal();
    tiles_[y][x] = std::move(tile);
}

void GameMap::reveal(int x, int y) {
    if (inBounds(x, y)) tiles_[y][x]->reveal();
}

void GameMap::revealNeighbors(int x, int y) {
    reveal(x, y);
    reveal(x - 1, y);
    reveal(x + 1, y);
    reveal(x, y - 1);
    reveal(x, y + 1);
}

bool GameMap::randomFreeSand(int& x, int& y) const {
    for (int attempt = 0; attempt < 500; ++attempt) {
        int cx = rnd::range(1, width_ - 2);
        int cy = rnd::range(1, height_ - 2);
        if (isCorner(cx, cy)) continue;
        if (tiles_[cy][cx]->getSymbol() != '.') continue;
        x = cx; y = cy;
        return true;
    }
    return false;
}

void GameMap::addWaterPatches(int count) {
    
    for (int i = 0; i < count; ++i) {
        int x, y;
        if (!randomFreeSand(x, y)) continue;
        tiles_[y][x] = std::make_unique<Water>();
    }
}

void GameMap::addNatives(int count) {
    for (int i = 0; i < count; ++i) {
        int x, y;
        if (!randomFreeSand(x, y)) return;
        tiles_[y][x] = std::make_unique<Native>();
    }
}

void GameMap::addPits(int count) {
    for (int i = 0; i < count; ++i) {
        int x, y;
        if (!randomFreeSand(x, y)) return;
        tiles_[y][x] = std::make_unique<Pit>();
    }
}

void GameMap::addCrocodiles(int count) {
    for (int i = 0; i < count; ++i) {
        int x, y;
        if (!randomFreeSand(x, y)) return;
        tiles_[y][x] = std::make_unique<Crocodile>();
    }
}

void GameMap::addArrows(int count) {
    for (int i = 0; i < count; ++i) {
        int x, y;
        if (!randomFreeSand(x, y)) return;
        switch (rnd::range(0, 3)) {
            case 0: tiles_[y][x] = std::make_unique<ArrowUp>();    break;
            case 1: tiles_[y][x] = std::make_unique<ArrowDown>();  break;
            case 2: tiles_[y][x] = std::make_unique<ArrowLeft>();  break;
            default: tiles_[y][x] = std::make_unique<ArrowRight>(); break;
        }
    }
}

void GameMap::addTreasure() {
    int x, y;
    if (!randomFreeSand(x, y)) return;
    tiles_[y][x] = std::make_unique<Treasure>();
}

bool GameMap::validateMap() const {

    if (!isPassable(1, 1) || !isPassable(width_ - 2, height_ - 2)) {
        std::cerr << "Валидация: стартовые позиции непроходимы\n";
        return false;
    }

    for (int i = 0; i < width_; ++i) {
        if (!isPassable(i, 0) || !isPassable(i, height_ - 1)) {
            std::cerr << "Валидация: внешнее кольцо непроходимо (горизонталь)\n";
            return false;
        }
    }
    for (int j = 0; j < height_; ++j) {
        if (!isPassable(0, j) || !isPassable(width_ - 1, j)) {
            std::cerr << "Валидация: внешнее кольцо непроходимо (вертикаль)\n";
            return false;
        }
    }

    std::vector<std::vector<bool>> visited(height_, std::vector<bool>(width_, false));
    std::queue<std::pair<int, int>> q;
    q.push({1, 1});
    visited[1][1] = true;

    int reachableCount = 0;
    bool treasureFound = false;

    const int dx[4] = {0, 0, -1, 1};
    const int dy[4] = {-1, 1, 0, 0};

    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();
        ++reachableCount;

        if (tiles_[y][x]->getSymbol() == '$') treasureFound = true;

        for (int i = 0; i < 4; ++i) {
            int nx = x + dx[i], ny = y + dy[i];
            if (!inBounds(nx, ny) || visited[ny][nx] || !isPassable(nx, ny)) continue;
            visited[ny][nx] = true;
            q.push({nx, ny});
        }
    }

    int passableCount = 0;
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (isPassable(x, y)) ++passableCount;
        }
    }

    if (passableCount != reachableCount) {
        std::cerr << "Валидация не пройдена: достижимо " << reachableCount 
                  << " из " << passableCount << " проходимых клеток\n";
        return false;
    }

    if (!treasureFound) {
        std::cerr << "Валидация не пройдена: сокровище недостижимо\n";
        return false;
    }

    std::cerr << "Валидация пройдена: все " << passableCount << " клеток достижимы\n";
    return true;
}
void GameMap::generate(int waterPatches, int natives, int pits, int crocodiles, int arrows) {
    const int MAX_ATTEMPTS = 200;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt) {
        clearToSand();
        addWaterPatches(waterPatches);
        addNatives(natives);
        addPits(pits);
        addCrocodiles(crocodiles);
        addArrows(arrows);
        addTreasure();
        
        if (validateMap()) {
            reveal(1, 1);
            reveal(width_ - 2, height_ - 2);
            for (int i = 0; i < width_; ++i) {
                reveal(i, 0);
                reveal(i, height_ - 1);
            }
            for (int j = 0; j < height_; ++j) {
                reveal(0, j);
                reveal(width_ - 1, j);
            }
            return;
        }
    }

    clearToSand();
    addTreasure();
    reveal(1, 1);
    reveal(width_ - 2, height_ - 2);
    std::cerr << "Предупреждение: карта сгенерирована в упрощённом режиме\n";
}

void GameMap::draw(const std::vector<std::unique_ptr<Player>>& players) const {
    std::cout << "\033[2J\033[H";
    std::cout << "  ШАКАЛ: найди сокровище первым!\n\n";

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            int here = 0;
            bool human = false;
            for (const auto& p : players) {
                if (p->getX() == x && p->getY() == y) { ++here; human = human || !p->isBot(); }
            }

            if (here > 1) { std::cout << "\033[33m & \033[0m"; continue; }
            if (here == 1) {
                bool drawn = false;
                for (const auto& p : players) {
                    if (p->getX() == x && p->getY() == y) {
                        const Tile* t = tiles_[y][x].get();
                        
                        if (p->isBot()) {
                            const BotPlayer* bot = dynamic_cast<const BotPlayer*>(p.get());
                            if (bot && bot->getMood() == BotMood::SeekingRevenge) {
                                std::cout << "\033[31m[B!]\033[0m";
                            if (t->isTreasure()) std::cout << "\033[38;2;255;215;0m$\033[0m";
                            } else {
                                std::cout << "\033[31m[B]\033[0m";
                                if (t->isTreasure()) std::cout << "\033[38;2;255;215;0m$\033[0m";
                            }
                        } else {
                            std::cout << "\033[32m[P]\033[0m";
                            if (t->isTreasure()) std::cout << "\033[38;2;255;215;0m$\033[0m";
                        }
                        drawn = true;
                        break;
                    }
                }
                if (drawn) continue;
            }
            const Tile* t = tiles_[y][x].get();
            if (!t->isRevealed()) { std::cout << " # "; continue; }

            bool isBorder = (x == 0 || x == width_ - 1 || y == 0 || y == height_ - 1);
            if (isBorder) {
                std::cout << "   ";
            } else {
                std::cout << t->getColor() << ' ' << t->getSymbol() << " \033[0m";
            }
        }
        std::cout << "\n";
    }

    std::cout << "\nЛегенда: \033[32mP\033[0m игрок  \033[31mB\033[0m бот  \033[31mB!\033[0m бот в ярости  "
             ". песок  \033[34m~\033[0m вода  \033[38;2;255;215;0m$\033[0m сокровище  \033[35mN\033[0m туземец  "
             "\033[90mO\033[0m яма  \033[32mC\033[0m крокодил  \033[36m^v<>\033[0m стрелки  # закрыто\n";
}