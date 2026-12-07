#ifndef GAME_MAP_HPP
#define GAME_MAP_HPP

#include <vector>
#include <memory>
#include "tile.hpp"

class Player;

class GameMap {
public:
    GameMap(int w, int h);

    void generate(int waterPatches = 2, int natives = 2, int pits = 2,
                  int crocodiles = 2, int arrows = 8);
    bool validateMap() const;

    void reveal(int x, int y);
    void revealNeighbors(int x, int y);
    void setTile(int x, int y, std::unique_ptr<Tile> tile);

    Tile*       getTile(int x, int y);
    const Tile* getTile(int x, int y) const;

    bool inBounds(int x, int y)  const;
    bool isPassable(int x, int y) const;

    void draw(const std::vector<std::unique_ptr<Player>>& players) const;

    int getWidth()  const { return width_;  }
    int getHeight() const { return height_; }

private:
    std::vector<std::vector<std::unique_ptr<Tile>>> tiles_;
    int width_, height_;

    void clearToSand();
    void addWaterPatches(int count);
    void addNatives(int count);
    void addPits(int count);
    void addCrocodiles(int count);
    void addArrows(int count);
    void addTreasure();
    bool randomFreeSand(int& x, int& y) const;
    bool isCorner(int x, int y) const;
};

#endif