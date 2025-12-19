#include "Utilities.h"
#include "Constants.h"
#include <random>

int Utilities::randInt(int min, int max) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng);
}

std::pair<int,int> Utilities::randomPosition() {
    return { randInt(0, GRID_WIDTH - 1), randInt(0, GRID_HEIGHT - 1) };
}
