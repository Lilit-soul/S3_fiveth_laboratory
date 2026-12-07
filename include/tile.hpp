#ifndef TILE_HPP
#define TILE_HPP

#include <string>
#include <utility>
#include <sstream>

class Player;
class GameMap;

struct StepResult {
    std::string message;
    bool treasure  = false;
    bool skipTurn  = false;
    bool resetStart = false;
    bool moved     = false;
    bool chain     = false;
};

class Tile {
public:
    virtual ~Tile() = default;
    virtual char  getSymbol() const = 0;
    virtual bool  isPassable() const { return true; }
    virtual bool  isHazardous() const { return false; }
    virtual StepResult onStep(Player& player, GameMap& map) = 0;

    virtual std::string getColor() const { return color_; }
    virtual std::string getName() const { return "Клетка"; }

    bool isRevealed() const { return revealed_; }
    void reveal()           { revealed_ = true; }

    bool isTreasure() const { return getSymbol() == '$'; }

protected:
    Tile(std::string color) : color_(std::move(color)) {}

private:
    bool revealed_ = false;
    std::string color_;
};

class Sand : public Tile {
public:
    Sand() : Tile("") {}
    char getSymbol() const override { return '.'; }
    std::string getName() const override { return "Песок"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Water : public Tile {
public:
    Water() : Tile("\033[34m") {}
    char getSymbol() const override { return '~'; }
    bool isPassable() const override { return false; }
    std::string getColor() const override { return "\033[34m"; }
    std::string getName() const override { return "Вода"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Treasure : public Tile {
public:
    Treasure() : Tile("\033[33m") {}
    char getSymbol() const override { return '$'; }
    std::string getColor() const override { return "\033[38;2;255;215;0m"; }
    std::string getName() const override { return "Сокровище"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Native : public Tile {
public:
    Native() : Tile("\033[35m") {}
    char getSymbol() const override { return 'N'; }
    std::string getColor() const override { return "\033[35m"; }
    std::string getName() const override { return "Туземец"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Pit : public Tile {
public:
    Pit() : Tile("\033[90m") {}
    char getSymbol() const override { return 'O'; }
    bool isHazardous() const override { return true; }
    std::string getColor() const override { return "\033[90m"; }
    std::string getName() const override { return "Яма"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Crocodile : public Tile {
public:
    Crocodile() : Tile("\033[32m") {}
    char getSymbol() const override { return 'C'; }
    bool isHazardous() const override { return true; }
    std::string getColor() const override { return "\033[32m"; }
    std::string getName() const override { return "Крокодил"; }
    StepResult onStep(Player& player, GameMap& map) override;
};

class Arrow : public Tile {
public:
    Arrow(int dx, int dy) : Tile("\033[36m"), dx_(dx), dy_(dy) {}
    char getSymbol() const override = 0;
    bool isHazardous() const override { return true; }
    std::string getColor() const override { return "\033[36m"; }
    std::string getName() const override { return "Стрелка"; }
    StepResult onStep(Player& player, GameMap& map) override;

protected:
    int dx_, dy_;
};

class ArrowUp    : public Arrow { public: ArrowUp()    : Arrow( 0, -1) {} char getSymbol() const override { return '^'; } };
class ArrowDown  : public Arrow { public: ArrowDown()  : Arrow( 0,  1) {} char getSymbol() const override { return 'v'; } };
class ArrowLeft  : public Arrow { public: ArrowLeft()  : Arrow(-1,  0) {} char getSymbol() const override { return '<'; } };
class ArrowRight : public Arrow { public: ArrowRight() : Arrow( 1,  0) {} char getSymbol() const override { return '>'; } };

#endif