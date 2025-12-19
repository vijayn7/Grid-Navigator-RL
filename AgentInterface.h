#pragma once
#include <array>
#include "World.h"
#include "Constants.h"

enum Action { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };

struct StepResult {
    std::array<int,4> state;      // px, py, gx, gy
    double reward;
    bool done;
};

class AgentInterface {
    World& world;
    int stepCount = 0;

public:
    explicit AgentInterface(World& w) : world(w) {}

    std::array<int,4> reset();
    StepResult step(Action a);
};