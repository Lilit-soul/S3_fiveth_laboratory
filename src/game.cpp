#include "game.hpp"
#include "input.hpp"

#include <iostream>
#include <algorithm>
#include <unistd.h>

Game::Game(int width, int height, std::unique_ptr<BotStrategy> strategy)
    : map_(width, height) {

    map_.generate(/*waterPatches=*/7, /*natives=*/3, /*pits=*/2,
                  /*crocodiles=*/2, /*arrows=*/8);

    players_.push_back(std::make_unique<HumanPlayer>(1, 1, "Игрок"));
    players_.push_back(std::make_unique<BotPlayer>(width - 2, height - 2, "Бот", std::move(strategy)));
}

bool Game::resolveTileEffects(Player& player) {
    std::vector<std::pair<int, int>> visited{{player.getX(), player.getY()}};
    std::string msg;

    for (int guard = 0; guard < 64; ++guard) {
        Tile* tile = map_.getTile(player.getX(), player.getY());
        if (!tile) break;

        char foundEvent = peekTile(player.getX(), player.getY());
        if (foundEvent == '$') {
            message_ = player.getName() + " нашёл \033[38;2;255;215;0mСОКРОВИЩЕ!\033[0m";
            return true;
        }

        map_.reveal(player.getX(), player.getY());

        StepResult r = tile->onStep(player, map_);

        if (!r.message.empty()) {
            if (!msg.empty()) msg += " ";
            msg += r.message;
        }

        if (r.treasure) { message_ = msg; return true; }
        if (r.skipTurn) {
            player.addSkipTurns(1);
            message_ = msg;
            return false;
        }
        if (r.resetStart) {
            message_ = msg;
            return false;
        }
        if (!r.chain) break;

        std::pair<int, int> pos{player.getX(), player.getY()};
        if (std::find(visited.begin(), visited.end(), pos) != visited.end()) {
            player.resetToStart();
            map_.reveal(player.getX(), player.getY());
            msg += " Цикл стрелок — " + player.getName() + " возвращён на старт.";
            break;
        }
        visited.push_back(pos);
    }

    message_ = msg;
    return false;
}

void Game::checkCollision(int activeIdx) {
    Player& active = *players_[activeIdx];
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        if (i == activeIdx) continue;
        Player& other = *players_[i];
        if (other.getX() == active.getX() && other.getY() == active.getY()) {
            other.resetToStart();
            map_.reveal(other.getX(), other.getY());

            std::string msg = active.getName() + " столкнулся с " + other.getName()
                            + " и вытолкнул его на старт!";
            if (!message_.empty()) message_ += " ";
            message_ += msg;

            if (BotPlayer* bot = dynamic_cast<BotPlayer*>(players_[i].get())) {
                bot->notifyWasPushed(active.getX(), active.getY());
            }
            if (BotPlayer* bot = dynamic_cast<BotPlayer*>(players_[activeIdx].get())) {
                bot->notifyPushedOther();
            }
        }
    }
}

void Game::drawStatus() const {
    std::cout << "Ход №" << moves_
              << " | сейчас ходит: " << players_[turn_]->describe() << "\n";
    if (!message_.empty()) std::cout << "Событие: " << message_ << "\n";
}

void Game::finish(const std::string& reason) {
    map_.draw(players_);
    drawStatus();
    std::cout << "\n  ИГРА ОКОНЧЕНА\n" << reason << "\n";
    std::cout << "Нажмите любую клавишу для выхода...";
    std::cout << std::flush;
    input::flush();
    input::getch();
    std::cout << "\n";
}

char Game::peekTile(int x, int y) {
    Tile* tile = map_.getTile(x, y);
    if (!tile || tile->isRevealed()) return '\0';

    char symbol = tile->getSymbol();
    bool isSpecialEvent = (symbol == '$' || symbol == 'C' || symbol == 'N');

    if (isSpecialEvent) {
        tile->reveal();
        map_.draw(players_);
        std::cout << "⚠ Обнаружено: ";
        if (symbol == '$') std::cout << "СОКРОВИЩЕ!";
        else if (symbol == 'C') std::cout << "КРОКОДИЛ!";
        else if (symbol == 'N') std::cout << "ТУЗЕМЕЦ!";
        std::cout << "\n";

        if (symbol != '$') {
            usleep(1000000);
        }
    }
    return symbol;
}

void Game::run() {
    while (true) {
        map_.draw(players_);
        drawStatus();

        Player& current = *players_[turn_];

        if (current.hasSkipTurn()) {
            current.consumeSkipTurn();
            message_ = current.getName() + " угодил в яму (пропуск хода).";
            map_.draw(players_);
            drawStatus();
            usleep(600000);
            turn_ = (turn_ + 1) % static_cast<int>(players_.size());
            continue;
        }

        if (current.isBot()) {
            BotPlayer* bot = dynamic_cast<BotPlayer*>(&current);
            if (bot) {
                for (const auto& p : players_) {
                    if (!p->isBot()) {
                        bot->setOpponentPosition(p->getX(), p->getY());
                        if (bot->getMood() == BotMood::SeekingRevenge) {
                            bot->updateRevengeTarget(p->getX(), p->getY());
                        }
                        break;
                    }
                }
            }
        }

        auto [dx, dy] = current.chooseDirection(map_);

        if (dx == -999 && dy == -999) {
            std::cout << "\nВыход из игры.\n";
            return;
        }

        if (dx == 0 && dy == 0) {
            message_ = current.getName() + ": ход пропущен.";
            map_.draw(players_);
            drawStatus();
            usleep(400000);
            turn_ = (turn_ + 1) % static_cast<int>(players_.size());
            continue;
        }

        int targetX = current.getX() + dx;
        int targetY = current.getY() + dy;

        char foundEvent = peekTile(targetX, targetY);

        if (foundEvent == '$') {
            message_ = current.getName() + " нашёл \033[38;2;255;215;0mСОКРОВИЩЕ!\033[0m";
            map_.draw(players_);
            drawStatus();
            usleep(600000);
            finish("\033[38;2;255;215;0mПобедил " + current.getName() + "!\033[0m\n");
            return;
        }

        bool moved = current.tryMove(map_, dx, dy);

        if (!moved) {
            message_ = current.getName() + ": туда нельзя пройти.";
            map_.draw(players_);
            drawStatus();
            usleep(400000);
            turn_ = (turn_ + 1) % static_cast<int>(players_.size());
            continue;
        }

        ++moves_;
        map_.reveal(current.getX(), current.getY());

        if (resolveTileEffects(current)) {
            map_.draw(players_);
            drawStatus();
            usleep(600000);
            finish("\033[38;2;255;215;0mПобедил " + current.getName() + "!\033[0m\n");
            return;
        }

        checkCollision(turn_);

        map_.draw(players_);
        drawStatus();

        bool importantEvent = !message_.empty() &&
            (message_.find("пропустил ход") != std::string::npos ||
             message_.find("крокодилом") != std::string::npos ||
             message_.find("яму") != std::string::npos ||
             message_.find("туземца") != std::string::npos ||
             message_.find("столкнулся") != std::string::npos ||
             message_.find("Цикл стрелок") != std::string::npos ||
             message_.find("Стрелка") != std::string::npos);

        if (importantEvent) {
            usleep(1000000);
        } else {
            usleep(400000);
        }

        turn_ = (turn_ + 1) % static_cast<int>(players_.size());
    }
}