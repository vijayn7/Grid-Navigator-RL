#pragma once
#include <utility>
#include "Player.h"

class World {
    Player& player;
    int goalX = 0;
    int goalY = 0;

public:
    explicit World(Player& p) : player(p) {}

    void startNewEpisode();
    bool isGoalReached() const;

    std::pair<int,int> getGoal() const { return {goalX, goalY}; }
    Player& getPlayer() { return player; }

private:
    void spawnGoal();
};
