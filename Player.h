#pragma once
#include <utility>
#include "Constants.h"

class Player {
    int x = 0;
    int y = 0;

public:
    void setPosition(int newX, int newY) { x = newX; y = newY; }
    std::pair<int,int> getPosition() const { return {x,y}; }

    void moveUp()    { if (y > 0) y--; }
    void moveDown()  { if (y < GRID_HEIGHT - 1) y++; }
    void moveLeft()  { if (x > 0) x--; }
    void moveRight() { if (x < GRID_WIDTH - 1) x++; }
};
