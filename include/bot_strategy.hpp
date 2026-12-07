#ifndef BOT_STRATEGY_HPP
#define BOT_STRATEGY_HPP

#include <utility>
#include <string>
#include <memory>

class Player;
class GameMap;

class BotStrategy {
public:
    virtual ~BotStrategy() = default;
    virtual std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) = 0;
    virtual std::string getName() const = 0;
    virtual void setOpponent(int x, int y) { (void)x; (void)y; }
};

class RandomStrategy : public BotStrategy {
public:
    std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) override;
    std::string getName() const override { return "Random"; }
};

class ExplorerStrategy : public BotStrategy {
public:
    std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) override;
    std::string getName() const override { return "Explorer"; }
private:
    RandomStrategy fallback_;
};

class AdventurerStrategy : public BotStrategy {
public:
    std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) override;
    std::string getName() const override { return "Adventurer"; }
private:
    RandomStrategy fallback_;
    std::pair<int, int> currentTarget_ = {-1, -1};
    bool isTargetValid(const GameMap& map, int x, int y) const;
};

class SmartAdventurerStrategy : public BotStrategy {
public:
    std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) override;
    std::string getName() const override { return "SmartAdventurer"; }
    void setOpponent(int x, int y) override {
        oppX_ = x; oppY_ = y; hasOpponent_ = true;
    }
private:
    RandomStrategy fallback_;
    std::pair<int, int> currentTarget_ = {-1, -1};
    int oppX_ = -1, oppY_ = -1;
    bool hasOpponent_ = false;
    bool isTargetValid(const GameMap& map, int x, int y) const;
    int manhattan(int x1, int y1, int x2, int y2) const;
};

class AggressiveStrategy : public BotStrategy {
public:
    void setTarget(int x, int y) { targetX_ = x; targetY_ = y; hasTarget_ = true; }
    std::pair<int, int> chooseMove(const Player& bot, const GameMap& map) override;
    std::string getName() const override { return "Aggressive"; }
private:
    int targetX_ = -1, targetY_ = -1;
    bool hasTarget_ = false;
    ExplorerStrategy fallback_;
};

std::unique_ptr<BotStrategy> makeStrategy(const std::string& name);

#endif