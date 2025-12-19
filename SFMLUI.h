#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "AgentInterface.h"
#include "Constants.h"

class QLearningAgent; // forward decl

class SFMLUI {
public:
    SFMLUI(AgentInterface& env, QLearningAgent* agent = nullptr, int cellSize = 48);
    void run();

private:
    AgentInterface& env;
    QLearningAgent* agent;
    int cellSize;
    sf::RenderWindow window;
    sf::RenderWindow curveWindow;
    std::array<int,4> state{};
    std::vector<sf::Vector2i> trail;
    std::size_t maxTrail = 200;
    bool trainingMode = true;
    Action lastAction = Action::UP;
    int episodeCount = 1;
    int stepInEpisode = 0;
    double cumulativeReward = 0.0;
    sf::Font font;
    bool fontLoaded = false;
    bool showQOverlay = true;
    sf::Clock stepClock;
    sf::Clock skipClock;

    void drawScene();
    void drawRewardHeatmap(sf::RenderTarget& target);
    void drawGrid(sf::RenderTarget& target);
    void drawTrail(sf::RenderTarget& target);
    void drawAgent(sf::RenderTarget& target, int x, int y);
    void drawGoal(sf::RenderTarget& target, int x, int y);
    void drawActionIndicator(sf::RenderTarget& target, int x, int y);
    void drawProgressBar(sf::RenderTarget& target);
    void drawMetrics(sf::RenderTarget& target);
    void drawQValues(sf::RenderTarget& target);
    void drawLearningCurveWindow();

    void handleStepResult(const StepResult& res, Action action, bool stepped);
    static std::string actionToString(Action a);
    static sf::Color rewardColor(double reward);
    void skipEpisodes(int delta);
};
