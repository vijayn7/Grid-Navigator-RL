#include "AgentInterface.h"

std::array<int,4> AgentInterface::reset() {
    stepCount = 0;
    world.startNewEpisode();

    auto [px, py] = world.getPlayer().getPosition();
    auto [gx, gy] = world.getGoal();
    return {px, py, gx, gy};
}

StepResult AgentInterface::step(Action a) {
    auto& player = world.getPlayer();

    // Current state
    auto [px0, py0] = player.getPosition();
    auto [gx, gy] = world.getGoal();

    // Check attempted move validity against boundaries
    bool invalid = false;
    if (a == UP) {
        invalid = (py0 == 0);
    } else if (a == DOWN) {
        invalid = (py0 == GRID_HEIGHT - 1);
    } else if (a == LEFT) {
        invalid = (px0 == 0);
    } else if (a == RIGHT) {
        invalid = (px0 == GRID_WIDTH - 1);
    }

    // Apply action only if valid
    if (!invalid) {
        if (a == UP) player.moveUp();
        else if (a == DOWN) player.moveDown();
        else if (a == LEFT) player.moveLeft();
        else if (a == RIGHT) player.moveRight();
    }

    stepCount++;

    // Compute reward
    auto [px1, py1] = player.getPosition();
    bool reached = world.isGoalReached();
    bool done = reached || (stepCount >= MAX_EPISODE_STEPS);

    double reward;
    if (invalid) {
        reward = REWARD_OUT_OF_BOUNDS;
    } else if (reached) {
        reward = REWARD_GOAL;
    } else {
        // Potential-based shaping using Manhattan distance improvement
        int oldDist = std::abs(px0 - gx) + std::abs(py0 - gy);
        int newDist = std::abs(px1 - gx) + std::abs(py1 - gy);
        int delta = oldDist - newDist; // >0 when getting closer
        reward = REWARD_STEP + PROXIMITY_SCALE * static_cast<double>(delta);
    }

    return {{px1, py1, gx, gy}, reward, done};
}
