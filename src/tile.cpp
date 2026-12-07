#include "tile.hpp"
#include "player.hpp"
#include "game_map.hpp"
#include "random.hpp"

#include <memory>
#include <sstream>

StepResult Sand::onStep(Player&, GameMap&) {
    return {};
}

StepResult Water::onStep(Player&, GameMap&) {
    return {};
}

StepResult Treasure::onStep(Player& player, GameMap&) {
    StepResult r;
    r.treasure = true;
    r.message  = player.getName() + " нашёл СОКРОВИЩЕ!";
    return r;
}

StepResult Native::onStep(Player& player, GameMap& map) {
    StepResult r;

    const int oldX = player.getX();
    const int oldY = player.getY();

    int nx = oldX, ny = oldY;
    for (int attempt = 0; attempt < 300; ++attempt) {
        int cx = rnd::range(1, map.getWidth()  - 2);
        int cy = rnd::range(1, map.getHeight() - 2);

        if (!map.isPassable(cx, cy))               continue;
        if (cx == oldX && cy == oldY)              continue;
        if (cx == 1 && cy == 1)                    continue;
        if (cx == map.getWidth() - 2 && cy == map.getHeight() - 2) continue;

        Tile* targetTile = map.getTile(cx, cy);
        
        if (targetTile && targetTile->getSymbol() == '$') continue;
        nx = cx; ny = cy;
        break;
    }

    map.setTile(oldX, oldY, std::make_unique<Sand>());

    std::ostringstream ss;
    ss << player.getName() << " встретил туземца и перенесён в ("
       << nx << "," << ny << ").";
    r.message = ss.str();

    if (nx != oldX || ny != oldY) {
        player.setPosition(nx, ny);
        r.moved = true;
        r.chain = true;
    }
    return r;
}

StepResult Pit::onStep(Player& player, GameMap&) {
    StepResult r;
    r.skipTurn = true;
    r.message  = player.getName() + " провалился в яму и пропускает следующий ход!";
    return r;
}

StepResult Crocodile::onStep(Player& player, GameMap& map) {
    StepResult r;
    player.resetToStart();
    map.reveal(player.getX(), player.getY());
    r.resetStart = true;
    r.message    = player.getName() + " съеден крокодилом и возвращён на старт!";
    return r;
}

StepResult Arrow::onStep(Player& player, GameMap& map) {
    StepResult r;

    const int nx = player.getX() + dx_;
    const int ny = player.getY() + dy_;

    std::ostringstream ss;

    if (map.isPassable(nx, ny)) {
        Tile* targetTile = map.getTile(nx, ny);

        if (targetTile && !targetTile->isRevealed() && targetTile->getSymbol() == '$') {
            map.reveal(nx, ny);
            ss << "Стрелка '" << getSymbol() << "' указывает на СОКРОВИЩЕ!";
            r.message = ss.str();
            r.treasure = true;
            r.moved = false;
            r.chain = false;
            return r;
        }

        player.setPosition(nx, ny);
        map.reveal(nx, ny);
        r.moved = true;
        r.chain = true;
        ss << "Стрелка '" << getSymbol() << "' переместила " << player.getName()
           << " в (" << nx << "," << ny << ").";
    } else {
        ss << "Стрелка '" << getSymbol() << "' упёрлась в препятствие.";
    }
    r.message = ss.str();
    return r;
}