#ifndef CONSTANTS_H
#define CONSTANTS_H

// Grid dimensions
constexpr int GRID_WIDTH = 10;
constexpr int GRID_HEIGHT = 10;

// Agent parameters
constexpr int MAX_EPISODE_STEPS = 50;
constexpr double REWARD_GOAL = 1.0;
constexpr double REWARD_STEP = -0.01;
constexpr double REWARD_OUT_OF_BOUNDS = -1.0; // large negative for invalid moves
constexpr double PROXIMITY_SCALE = 0.05;      // scales reward by distance improvement

#endif // CONSTANTS_H