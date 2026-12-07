#ifndef PLAYER_HPP
#define PLAYER_HPP

#include <string>
#include <memory>
#include <utility>

class GameMap;
class BotStrategy;

enum class MoveStatus {
    Moved,
    Skipped,
    Quit
};

class Player {
public:
    Player(int x, int y, std::string name)
        : x_(x), y_(y), startX_(x), startY_(y), name_(std::move(name)) {}

    virtual ~Player() = default;

    virtual std::pair<int, int> chooseDirection(const GameMap& map) = 0;

    virtual MoveStatus  makeMove(GameMap& map) = 0;
    virtual bool        isBot() const          = 0;
    virtual std::string describe() const { return name_; }

    int  getX() const { return x_; }
    int  getY() const { return y_; }
    int  getStartX() const { return startX_; }
    int  getStartY() const { return startY_; }
    const std::string& getName() const { return name_; }

    void setPosition(int x, int y) { x_ = x; y_ = y; }
    void resetToStart()            { x_ = startX_; y_ = startY_; }

    void addSkipTurns(int n)   { skipTurns_ += n; }
    bool hasSkipTurn() const   { return skipTurns_ > 0; }
    void consumeSkipTurn()     { if (skipTurns_ > 0) --skipTurns_; }

    bool tryMove(GameMap& map, int dx, int dy);

private:
    int x_, y_;
    int startX_, startY_;
    std::string name_;
    int skipTurns_ = 0;
};

class HumanPlayer : public Player {
public:
    HumanPlayer(int x, int y, std::string name) : Player(x, y, std::move(name)) {}

    std::pair<int, int> chooseDirection(const GameMap& map) override;
    MoveStatus makeMove(GameMap& map) override;
    bool       isBot() const override { return false; }
};

enum class BotMood { Normal, SeekingRevenge };

class AggressiveStrategy;

class BotPlayer : public Player {
public:
    BotPlayer(int x, int y, std::string name, std::unique_ptr<BotStrategy> strategy);

    std::pair<int, int> chooseDirection(const GameMap& map) override;
    MoveStatus  makeMove(GameMap& map) override;
    bool        isBot() const override { return true; }
    std::string describe() const override;

    void notifyWasPushed(int targetX, int targetY);
    void notifyPushedOther();
    void tick();

    BotMood getMood() const          { return mood_; }
    int     getMoodTurnsLeft() const { return moodTurnsLeft_; }

    void updateRevengeTarget(int x, int y);
    void setOpponentPosition(int x, int y);

private:
    BotMood mood_ = BotMood::Normal;
    int     moodTurnsLeft_ = 0;

    std::unique_ptr<BotStrategy>      baseStrategy_;
    std::unique_ptr<AggressiveStrategy> aggressiveStrategy_;
};

#endif