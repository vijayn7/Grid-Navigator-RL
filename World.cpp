#include "World.h"
#include "Utilities.h"

void World::spawnGoal() {
    auto ppos = player.getPosition();
    auto gpos = Utilities::randomPosition();
    while (gpos == ppos) {
        gpos = Utilities::randomPosition();
    }
    goalX = gpos.first;
    goalY = gpos.second;
}

void World::startNewEpisode() {
    auto start = Utilities::randomPosition();
    player.setPosition(start.first, start.second);
    spawnGoal();
}

bool World::isGoalReached() const {
    auto [px, py] = player.getPosition();
    return (px == goalX && py == goalY);
}