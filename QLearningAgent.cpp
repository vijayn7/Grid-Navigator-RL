#include "QLearningAgent.h"
#include <algorithm>

QLearningAgent::QLearningAgent(AgentInterface& env, QLearningParams params)
    : env(env), params(params), rng(std::random_device{}()) {
    // we have a state formed by (px, py, gx, gy) or (width * height)^2
    const int numStates = GRID_WIDTH * GRID_HEIGHT * GRID_WIDTH * GRID_HEIGHT;
    // Initialize Q-table with zeros
    qTable.assign(numStates, {0.0, 0.0, 0.0, 0.0});
}

int QLearningAgent::stateIndex(const std::array<int,4>& s) const {
    int px = s[0], py = s[1], gx = s[2], gy = s[3];
    // Map (px, py, gx, gy) to a unique index
    return (((px * GRID_HEIGHT + py) * GRID_WIDTH + gx) * GRID_HEIGHT + gy);
}

int QLearningAgent::selectActionEpsilonGreedy(int stateIdx) {
    // r is random number in [0,1)
    double r = uni01(rng);
    if (r < params.epsilon) {
        // Explore: random action
        return actionDist(rng);
    }

    // get the current row of Q-values
    const auto& qrow = qTable[stateIdx];

    //Find the action with the highest Q-value
    int best = 0;
    for (int a = 1; a < 4; ++a) {
        if (qrow[a] > qrow[best]) best = a;
    }

    // if there are multiple actions with the same max Q-value, pick randomly among them
    std::vector<int> bestActions;
    for (int a = 0; a < 4; ++a) {
        if (qrow[a] == qrow[best]) {
            bestActions.push_back(a);
        }
    }

    // Randomly select among the best actions
    std::uniform_int_distribution<int> dist(0, bestActions.size() - 1);
    return bestActions[dist(rng)];
}

void QLearningAgent::train(int episodes, std::ostream& os) {
    episodeReturns.clear();
    episodeSuccesses.clear();
    successes = 0;

    for (int ep = 1; ep <= episodes; ++ep) {
        std::array<int,4> sArr = env.reset();
        int s = stateIndex(sArr);

        double epReturn = 0.0;
        int steps = 0;

        while (true) {
            // Select action using epsilon-greedy policy
            int a = selectActionEpsilonGreedy(s);

            // Take action and observe result
            StepResult res = env.step(static_cast<Action>(a));
            epReturn += res.reward;
            steps++;

            // Get state after action
            int s2 = stateIndex(res.state);

            // Use greedyAction to find the best next Q-value
            double bestNext = qTable[s2][greedyAction(res.state)];

            // if done, target is just the reward else use Bellman equation
            double target = res.done ? res.reward : (res.reward + params.gamma * bestNext);

            // store the new Q-value using the Q-learning update rule
            qTable[s][a] += params.alpha * (target - qTable[s][a]);

            // Move to the next state
            s = s2;

            // Check for termination
            if (res.done) {
                if (res.reward == REWARD_GOAL) successes++;
                episodeSuccesses.push_back(res.reward == REWARD_GOAL ? 1 : 0);
                break;
            }
        }

        episodeReturns.push_back(epReturn);

        // Decay epsilon - each episode so that exploration decreases over time
        params.epsilon = std::max(params.epsilonMin, params.epsilon * params.epsilonDecay);

        if (ep % 100 == 0) {
            double successRate = static_cast<double>(successes) / ep;
            os << "Episode " << ep
               << " | return=" << epReturn
               << " | steps=" << steps
               << " | eps=" << params.epsilon
               << " | success=" << successRate
               << "\n";
        }
    }
}

int QLearningAgent::greedyAction(const std::array<int,4>& state) const {
    int idx = stateIndex(state);
    const auto& qrow = qTable[idx];

    // Find the action with the highest Q-value
    int best = 0;
    for (int a = 1; a < 4; ++a) {
        if (qrow[a] > qrow[best]) best = a;
    }

    // if there are multiple actions with the same max Q-value , pick randomly among them
    std::vector<int> bestActions;
    for (int a = 0; a < 4; ++a) {
        if (qrow[a] == qrow[best]) {
            bestActions.push_back(a);
        }
    }

    // Randomly select among the best actions
    std::uniform_int_distribution<int> dist(0, bestActions.size() - 1);
    return bestActions[dist(rng)];
}

std::array<double,4> QLearningAgent::getQValues(const std::array<int,4>& state) const {
    int idx = stateIndex(state);
    return qTable[idx];
}

void QLearningAgent::startOnlineTraining() {
    episodeReturns.clear();
    episodeSuccesses.clear();
    successes = 0;
    onlineEpisode = 1;
    onlineSteps = 0;
    onlineReturn = 0.0;
    onlineState = env.reset();
    onlineActive = true;
}

QLearningAgent::OnlineTrainUpdate QLearningAgent::trainOnlineStep() {
    if (!onlineActive) {
        startOnlineTraining();
    }

    OnlineTrainUpdate upd;
    int s = stateIndex(onlineState);

    // epsilon-greedy action
    int a = selectActionEpsilonGreedy(s);
    upd.action = a;

    // environment step
    StepResult res = env.step(static_cast<Action>(a));
    upd.step = res;
    onlineReturn += res.reward;
    onlineSteps++;

    // Q-learning update
    int s2 = stateIndex(res.state);
    double bestNext = qTable[s2][greedyAction(res.state)];
    double target = res.done ? res.reward : (res.reward + params.gamma * bestNext);
    qTable[s][a] += params.alpha * (target - qTable[s][a]);

    onlineState = res.state;

    if (res.done) {
        if (res.reward == REWARD_GOAL) successes++;
        episodeSuccesses.push_back(res.reward == REWARD_GOAL ? 1 : 0);
        episodeReturns.push_back(onlineReturn);
        upd.episodeDone = true;
        upd.episodeNumber = onlineEpisode;
        upd.episodeSteps = onlineSteps;
        upd.episodeReturn = onlineReturn;

        // decay epsilon
        params.epsilon = std::max(params.epsilonMin, params.epsilon * params.epsilonDecay);

        // prepare next episode
        onlineEpisode++;
        onlineSteps = 0;
        onlineReturn = 0.0;
        onlineState = env.reset();
    }

    upd.epsilon = params.epsilon;
    upd.successRate = onlineEpisode > 1 ? static_cast<double>(successes) / static_cast<double>(onlineEpisode - 1) : 0.0;
    upd.episodeNumber = onlineEpisode;
    upd.episodeSteps = onlineSteps;
    upd.episodeReturn = onlineReturn;
    return upd;
}

void QLearningAgent::fastForwardToEpisode(int targetEpisode) {
    if (targetEpisode < 1) return;
    if (!onlineActive) {
        startOnlineTraining();
    }

    while (onlineEpisode <= targetEpisode) {
        bool done = false;
        onlineSteps = 0;
        onlineReturn = 0.0;
        double lastReward = 0.0;

        while (!done) {
            int s = stateIndex(onlineState);
            int a = selectActionEpsilonGreedy(s);
            StepResult res = env.step(static_cast<Action>(a));

            onlineReturn += res.reward;
            onlineSteps++;
            lastReward = res.reward;

            int s2 = stateIndex(res.state);
            double bestNext = qTable[s2][greedyAction(res.state)];
            double target = res.done ? res.reward : (res.reward + params.gamma * bestNext);
            qTable[s][a] += params.alpha * (target - qTable[s][a]);

            onlineState = res.state;
            done = res.done;
        }

        // Episode finished
        bool success = (lastReward == REWARD_GOAL);
        if (success) successes++;
        episodeSuccesses.push_back(success ? 1 : 0);
        episodeReturns.push_back(onlineReturn);

        params.epsilon = std::max(params.epsilonMin, params.epsilon * params.epsilonDecay);

        onlineEpisode++;
        onlineSteps = 0;
        onlineReturn = 0.0;
        onlineState = env.reset();
    }
}
