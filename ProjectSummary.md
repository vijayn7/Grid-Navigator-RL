# Project Summary: Grid Navigator RL

## Overview
Grid Navigator RL is a reinforcement learning project where an agent navigates a grid environment to reach a goal. The project uses Q-learning for training the agent and SFML for visualizing the environment and agent behavior.

---

## File Breakdown

### 1. `AgentInterface.h` and `AgentInterface.cpp`
**Purpose**: Defines the interface between the agent and the environment.
- **Key Features**:
  - `reset()`: Resets the environment and returns the initial state.
  - `step(Action a)`: Executes an action, updates the environment, and returns the new state, reward, and termination status.
  - Implements reward logic, including penalties for out-of-bounds moves and proximity-based shaping.

---

### 2. `World.h` and `World.cpp`
**Purpose**: Represents the grid environment.
- **Key Features**:
  - `startNewEpisode()`: Resets the player and goal positions.
  - `isGoalReached()`: Checks if the player has reached the goal.
  - `spawnGoal()`: Places the goal randomly, ensuring it doesn’t overlap with the player.

---

### 3. `Player.h`
**Purpose**: Represents the agent’s position and movement.
- **Key Features**:
  - Movement methods (`moveUp`, `moveDown`, etc.) ensure the agent stays within grid boundaries.
  - `getPosition()`: Returns the current position of the agent.

---

### 4. `Utilities.h` and `Utilities.cpp`
**Purpose**: Provides helper functions for randomization.
- **Key Features**:
  - `randInt(min, max)`: Generates a random integer within a range.
  - `randomPosition()`: Generates a random position within the grid.

---

### 5. `Constants.h`
**Purpose**: Defines global constants for the project.
- **Key Features**:
  - Grid dimensions (`GRID_WIDTH`, `GRID_HEIGHT`).
  - Reward values (`REWARD_GOAL`, `REWARD_STEP`, `REWARD_OUT_OF_BOUNDS`).
  - Proximity scaling factor (`PROXIMITY_SCALE`).

---

### 6. `QLearningAgent.h` and `QLearningAgent.cpp`
**Purpose**: Implements the Q-learning algorithm.
- **Key Features**:
  - `train(episodes)`: Trains the agent over multiple episodes.
  - `greedyAction(state)`: Selects the best action based on Q-values.
  - `getQValues(state)`: Returns Q-values for the current state.
  - Uses epsilon-greedy strategy for exploration.

---

### 7. `SFMLUI.h` and `SFMLUI.cpp`
**Purpose**: Handles visualization using SFML.
- **Key Features**:
  - `run()`: Main loop for rendering and handling user input.
  - Visualizations:
    - Grid, agent, goal.
    - Reward heatmap.
    - Agent trail.
    - Q-values overlay.
    - Progress bar and metrics.
  - Keyboard controls:
    - Arrow keys: Move agent.
    - `Space`: Toggle autoplay.
    - `R`: Reset episode.
    - `[` and `]`: Skip ±100 episodes.
    - `H`: Toggle Q-values overlay.

---

### 8. `main.cpp`
**Purpose**: Entry point for the application.
- **Key Features**:
  - Initializes the environment, agent, and UI.
  - Trains the agent and starts the visualization loop.

---

### 9. `makefile`
**Purpose**: Automates the build process.
- **Key Features**:
  - Compiles all source files and links them into the executable `rl_grid`.

---

## How to Run
1. Build the project:
   ```bash
   cd /Users/vnannapu/Desktop/Projects/Grid-Navigator-RL
   make
   ```
2. Run the application:
   ```bash
   ./rl_grid
   ```

## Controls
- **Arrow keys**: Move the agent.
- **Space**: Toggle autoplay.
- **R**: Reset the episode.
- **[` and `]`**: Skip ±100 episodes.
- **H**: Toggle Q-values overlay.
- **Esc**: Close the application.

---

## Future Improvements
- Add dynamic obstacles to the grid.
- Implement additional RL algorithms (e.g., DQN).
- Enhance visualizations with more detailed metrics.
- Optimize reward shaping for faster convergence.

---

## Conclusion
Grid Navigator RL combines reinforcement learning with interactive visualizations to provide insights into agent behavior and learning dynamics. The modular design ensures extensibility for future enhancements.