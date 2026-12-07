#include "bot_strategy.hpp"
#include "player.hpp"
#include "game_map.hpp"
#include "tile.hpp"
#include "random.hpp"
#include <vector>
#include <queue>
#include <functional>
#include <algorithm>
#include <cmath>

namespace {

const int DX[4] = {0, 0, -1, 1};
const int DY[4] = {-1, 1, 0, 0};

bool canWalk(const GameMap& map, int x, int y) {
    if (!map.isPassable(x, y)) return false;
    const Tile* t = map.getTile(x, y);
    return !(t->isRevealed() && t->isHazardous());
}

std::pair<int, int> bfsDirection(const GameMap& map, int sx, int sy,
                                 const std::function<bool(int, int)>& isTarget) {
    const int W = map.getWidth();
    const int H = map.getHeight();

    std::vector<std::vector<bool>> visited(H, std::vector<bool>(W, false));
    std::vector<std::vector<int>>  px(H, std::vector<int>(W, -1));
    std::vector<std::vector<int>>  py(H, std::vector<int>(W, -1));

    std::queue<std::pair<int, int>> q;
    q.push({sx, sy});
    visited[sy][sx] = true;

    int fx = -1, fy = -1;

    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();

        if (!(x == sx && y == sy) && isTarget(x, y)) { fx = x; fy = y; break; }

        for (int i = 0; i < 4; ++i) {
            int nx = x + DX[i], ny = y + DY[i];
            if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
            if (visited[ny][nx]) continue;
            if (!canWalk(map, nx, ny)) continue;
            visited[ny][nx] = true;
            px[ny][nx] = x;
            py[ny][nx] = y;
            q.push({nx, ny});
        }
    }

    if (fx < 0) return {0, 0};

    int cx = fx, cy = fy;
    while (!(px[cy][cx] == sx && py[cy][cx] == sy)) {
        int tx = px[cy][cx];
        int ty = py[cy][cx];
        cx = tx; cy = ty;
    }
    return {cx - sx, cy - sy};
}

}

// RandomStrategy
std::pair<int, int> RandomStrategy::chooseMove(const Player& bot, const GameMap& map) {
    std::vector<int> order = {0, 1, 2, 3};
    std::shuffle(order.begin(), order.end(), rnd::engine());

    for (int i : order) {
        int nx = bot.getX() + DX[i], ny = bot.getY() + DY[i];
        if (canWalk(map, nx, ny)) return {DX[i], DY[i]};
    }
    for (int i : order) {
        int nx = bot.getX() + DX[i], ny = bot.getY() + DY[i];
        if (map.isPassable(nx, ny)) return {DX[i], DY[i]};
    }
    return {0, 0};
}


// ExplorerStrategy
std::pair<int, int> ExplorerStrategy::chooseMove(const Player& bot, const GameMap& map) {
    auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                            [&map](int x, int y) {
                                return !map.getTile(x, y)->isRevealed();
                            });
    if (dir.first == 0 && dir.second == 0) return fallback_.chooseMove(bot, map);
    return dir;
}


// AdventurerStrategy
bool AdventurerStrategy::isTargetValid(const GameMap& map, int x, int y) const {
    if (x < 0 || y < 0) return false;
    return !map.getTile(x, y)->isRevealed();
}

std::pair<int, int> AdventurerStrategy::chooseMove(const Player& bot, const GameMap& map) {
    const int W = map.getWidth();
    const int H = map.getHeight();

    if (isTargetValid(map, currentTarget_.first, currentTarget_.second)) {
        auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                                [this](int x, int y) {
                                    return x == currentTarget_.first && y == currentTarget_.second;
                                });
        if (dir.first != 0 || dir.second != 0) return dir;
    }

    std::vector<std::pair<int, int>> hiddenCells;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (!map.getTile(x, y)->isRevealed()) {
                hiddenCells.push_back({x, y});
            }
        }
    }

    if (hiddenCells.empty()) return fallback_.chooseMove(bot, map);

    std::vector<std::pair<int, int>> nearbyCells;
    for (const auto& [x, y] : hiddenCells) {
        int dist = std::abs(x - bot.getX()) + std::abs(y - bot.getY());
        if (dist <= 5) nearbyCells.push_back({x, y});
    }

    const auto& cellsToChoose = nearbyCells.empty() ? hiddenCells : nearbyCells;
    currentTarget_ = cellsToChoose[rnd::range(0, static_cast<int>(cellsToChoose.size()) - 1)];

    auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                            [this](int x, int y) {
                                return x == currentTarget_.first && y == currentTarget_.second;
                            });
    if (dir.first != 0 || dir.second != 0) return dir;

    return fallback_.chooseMove(bot, map);
}

// SmartAdventurerStrategy
bool SmartAdventurerStrategy::isTargetValid(const GameMap& map, int x, int y) const {
    if (x < 0 || y < 0) return false;
    return !map.getTile(x, y)->isRevealed();
}

int SmartAdventurerStrategy::manhattan(int x1, int y1, int x2, int y2) const {
    return std::abs(x1 - x2) + std::abs(y1 - y2);
}

std::pair<int, int> SmartAdventurerStrategy::chooseMove(const Player& bot, const GameMap& map) {
    const int W = map.getWidth();
    const int H = map.getHeight();
    const int OPPONENT_THREAT_RADIUS = 4;

    if (hasOpponent_ && oppX_ >= 0 && oppY_ >= 0) {
        int distToOpponent = manhattan(bot.getX(), bot.getY(), oppX_, oppY_);
        if (distToOpponent <= OPPONENT_THREAT_RADIUS) {
            auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                                    [this](int x, int y) {
                                        return x == oppX_ && y == oppY_;
                                    });
            if (dir.first != 0 || dir.second != 0) {
                currentTarget_ = {-1, -1};
                return dir;
            }
        }
    }

    if (isTargetValid(map, currentTarget_.first, currentTarget_.second)) {
        auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                                [this](int x, int y) {
                                    return x == currentTarget_.first && y == currentTarget_.second;
                                });
        if (dir.first != 0 || dir.second != 0) return dir;
    }

    std::vector<std::pair<int, int>> hiddenCells;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (!map.getTile(x, y)->isRevealed()) {
                hiddenCells.push_back({x, y});
            }
        }
    }

    if (hiddenCells.empty()) return fallback_.chooseMove(bot, map);

    std::vector<std::pair<int, int>> nearbyCells;
    for (const auto& [x, y] : hiddenCells) {
        int dist = std::abs(x - bot.getX()) + std::abs(y - bot.getY());
        if (dist <= 5) nearbyCells.push_back({x, y});
    }

    const auto& cellsToChoose = nearbyCells.empty() ? hiddenCells : nearbyCells;
    currentTarget_ = cellsToChoose[rnd::range(0, static_cast<int>(cellsToChoose.size()) - 1)];

    auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                            [this](int x, int y) {
                                return x == currentTarget_.first && y == currentTarget_.second;
                            });
    if (dir.first != 0 || dir.second != 0) return dir;

    return fallback_.chooseMove(bot, map);
}

// AggressiveStrategy
std::pair<int, int> AggressiveStrategy::chooseMove(const Player& bot, const GameMap& map) {
    if (!hasTarget_) return fallback_.chooseMove(bot, map);

    auto dir = bfsDirection(map, bot.getX(), bot.getY(),
                            [this](int x, int y) {
                                return x == targetX_ && y == targetY_;
                            });
    if (dir.first != 0 || dir.second != 0) return dir;
    return fallback_.chooseMove(bot, map);
}

// Фабрика
std::unique_ptr<BotStrategy> makeStrategy(const std::string& name) {
    if (name == "random") return std::make_unique<RandomStrategy>();
    if (name == "explorer") return std::make_unique<ExplorerStrategy>();
    if (name == "adventurer") return std::make_unique<AdventurerStrategy>();
    if (name == "smart") return std::make_unique<SmartAdventurerStrategy>();
    return nullptr;
}