#include "player.hpp"
#include "game_map.hpp"
#include "bot_strategy.hpp"
#include "input.hpp"

#include <iostream>
#include <utility>

bool Player::tryMove(GameMap& map, int dx, int dy) {
    if (dx == 0 && dy == 0) return false;
    const int nx = getX() + dx;
    const int ny = getY() + dy;

    map.reveal(nx, ny);

    if (!map.isPassable(nx, ny)) return false;
    setPosition(nx, ny);
    return true;
}


std::pair<int, int> HumanPlayer::chooseDirection(const GameMap&) {
    std::cout << "\nВаш ход (WASD / стрелки, Q — пропуск хода, Esc — выход): " << std::flush;
    input::flush();
    char key = input::getch();

    int dx = 0, dy = 0;

    if (key == '\033') {

        char a = input::getchTimeout(50);
        if (a == 0) {
            return {-999, -999};
        }
        char b = input::getchTimeout(50);
        if (a == '[') {
            switch (b) {
                case 'A': dy = -1; break;
                case 'B': dy =  1; break;
                case 'C': dx =  1; break;
                case 'D': dx = -1; break;
                default: break;
            }
        }
    } else {
        switch (key) {
            case 'w': case 'W': dy = -1; break;
            case 's': case 'S': dy =  1; break;
            case 'a': case 'A': dx = -1; break;
            case 'd': case 'D': dx =  1; break;
            case 'q': case 'Q': return {0, 0}; 
            default: return {0, 0};
        }
    }

    return {dx, dy};
}

MoveStatus HumanPlayer::makeMove(GameMap& map) {
    auto [dx, dy] = chooseDirection(map);
    if (dx == -999 && dy == -999) return MoveStatus::Quit;
    if (dx == 0 && dy == 0) return MoveStatus::Skipped;
    return tryMove(map, dx, dy) ? MoveStatus::Moved : MoveStatus::Skipped;
}



BotPlayer::BotPlayer(int x, int y, std::string name, std::unique_ptr<BotStrategy> strategy)
    : Player(x, y, std::move(name)),
      baseStrategy_(std::move(strategy)),
      aggressiveStrategy_(std::make_unique<AggressiveStrategy>()) {}

std::pair<int, int> BotPlayer::chooseDirection(const GameMap& map) {
    tick();

    BotStrategy* current = (mood_ == BotMood::SeekingRevenge)
                           ? aggressiveStrategy_.get()
                           : baseStrategy_.get();

    return current->chooseMove(*this, map);
}

MoveStatus BotPlayer::makeMove(GameMap& map) {
    auto [dx, dy] = chooseDirection(map);
    if (dx == 0 && dy == 0) return MoveStatus::Skipped;
    return tryMove(map, dx, dy) ? MoveStatus::Moved : MoveStatus::Skipped;
}

void BotPlayer::notifyWasPushed(int targetX, int targetY) {
    if (mood_ == BotMood::SeekingRevenge) {
        moodTurnsLeft_ += 5;
    } else {
        mood_ = BotMood::SeekingRevenge;
        moodTurnsLeft_ = 10;
        aggressiveStrategy_->setTarget(targetX, targetY);
    }
}

void BotPlayer::notifyPushedOther() {
    mood_ = BotMood::Normal;
    moodTurnsLeft_ = 0;
}

void BotPlayer::updateRevengeTarget(int x, int y) {
    if (mood_ == BotMood::SeekingRevenge) {
        aggressiveStrategy_->setTarget(x, y);
    }
}

void BotPlayer::tick() {
    if (mood_ == BotMood::Normal) return;
    if (--moodTurnsLeft_ <= 0) {
        mood_ = BotMood::Normal;
    }
}

void BotPlayer::setOpponentPosition(int x, int y) {
    if (baseStrategy_) baseStrategy_->setOpponent(x, y);
    if (aggressiveStrategy_) aggressiveStrategy_->setOpponent(x, y);
}

std::string BotPlayer::describe() const {
    std::string s = getName();
    if (mood_ == BotMood::SeekingRevenge) {
        s += " [!месть:" + std::to_string(moodTurnsLeft_) + "]";
    } else {
        s += " [" + baseStrategy_->getName() + "]";
    }
    return s;
}