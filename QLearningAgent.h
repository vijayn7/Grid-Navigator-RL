#pragma once
#include <vector>
#include <array>
#include <random>
#include <iostream>
#include "AgentInterface.h"

struct QLearningParams {
    double alpha = 0.1;
    double gamma = 0.99;
    double epsilon = 1.0;
    double epsilonMin = 0.05;
    double epsilonDecay = 0.995;
};

class QLearningAgent {
public:
    QLearningAgent(AgentInterface& env, QLearningParams params = {});

    void train(int episodes, std::ostream& os = std::cout);
    int greedyAction(const std::array<int,4>& state) const;
    std::array<double,4> getQValues(const std::array<int,4>& state) const;
    const std::vector<double>& getEpisodeReturns() const { return episodeReturns; }
    const std::vector<int>& getEpisodeSuccesses() const { return episodeSuccesses; }
    int currentEpisode() const { return onlineEpisode; }
    int currentEpisodeSteps() const { return onlineSteps; }
    double currentEpisodeReturn() const { return onlineReturn; }
    std::array<int,4> currentState() const { return onlineState; }

    struct OnlineTrainUpdate {
        StepResult step{};
        int action = 0;
        bool episodeDone = false;
        int episodeNumber = 1;
        int episodeSteps = 0;
        double episodeReturn = 0.0;
        double epsilon = 0.0;
        double successRate = 0.0;
    };

    void startOnlineTraining();
    OnlineTrainUpdate trainOnlineStep();
    void fastForwardToEpisode(int targetEpisode);

private:
    AgentInterface& env;
    QLearningParams params;
    std::vector<std::array<double,4>> qTable;
    mutable std::mt19937 rng;
    std::uniform_real_distribution<double> uni01{0.0, 1.0};
    std::uniform_int_distribution<int> actionDist{0, 3};
    int successes = 0;

    std::vector<double> episodeReturns;
    std::vector<int> episodeSuccesses;

    // Online training state
    bool onlineActive = false;
    std::array<int,4> onlineState{};
    int onlineEpisode = 1;
    int onlineSteps = 0;
    double onlineReturn = 0.0;

    int stateIndex(const std::array<int,4>& s) const;
    int selectActionEpsilonGreedy(int stateIdx);
};
