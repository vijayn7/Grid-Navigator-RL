#include "SFMLUI.h"
#include "QLearningAgent.h"
#include <SFML/Window/Event.hpp>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cstdint>

SFMLUI::SFMLUI(AgentInterface& env, QLearningAgent* agent, int cellSize)
        : env(env), agent(agent), cellSize(cellSize),
            window(sf::VideoMode(sf::Vector2u(static_cast<unsigned>(GRID_WIDTH * cellSize), static_cast<unsigned>(GRID_HEIGHT * cellSize))), "Grid Navigator RL"),
            curveWindow(sf::VideoMode(sf::Vector2u(280u, 200u)), "Learning Curve") {
    window.setFramerateLimit(60);
    curveWindow.setFramerateLimit(60);
    state = env.reset();
    trail.clear();
    trail.emplace_back(state[0], state[1]);

    // Try to load a readable font from a known macOS path, then fall back to local working directory.
    fontLoaded = font.openFromFile("/System/Library/Fonts/Supplemental/Arial.ttf");
    if (!fontLoaded) {
        fontLoaded = font.openFromFile("Arial.ttf");
    }
    if (!fontLoaded) {
        std::cerr << "Warning: Could not load font. Metrics overlay will be disabled.\n";
    }

    if (agent) {
        agent->startOnlineTraining();
    }
}

void SFMLUI::run() {
    while (window.isOpen()) {
        // Drain events to keep windows responsive (close via red button)
        while (auto ev = window.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) window.close();
        }
        while (auto ev = curveWindow.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) curveWindow.close();
        }

        bool stepped = false;
        StepResult res{};
        Action actionUsed = lastAction;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) {
            window.close();
            curveWindow.close();
        }

        // Skip ahead by training offline without rendering
        if (agent && skipClock.getElapsedTime().asMilliseconds() > 200) {
            const int skipSmall = 100;
            const int skipLarge = 500;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LBracket)) {
                agent->fastForwardToEpisode(agent->currentEpisode() + skipSmall);
                state = agent->currentState();
                trail.clear();
                trail.emplace_back(state[0], state[1]);
                episodeCount = agent->currentEpisode();
                stepInEpisode = agent->currentEpisodeSteps();
                cumulativeReward = agent->currentEpisodeReturn();
                skipClock.restart();
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RBracket)) {
                agent->fastForwardToEpisode(agent->currentEpisode() + skipLarge);
                state = agent->currentState();
                trail.clear();
                trail.emplace_back(state[0], state[1]);
                episodeCount = agent->currentEpisode();
                stepInEpisode = agent->currentEpisodeSteps();
                cumulativeReward = agent->currentEpisodeReturn();
                skipClock.restart();
            }
        }

        // Real-time training step
        if (agent && trainingMode && stepClock.getElapsedTime().asMilliseconds() >= 30) {
            auto upd = agent->trainOnlineStep();
            res = upd.step;
            actionUsed = static_cast<Action>(upd.action);
            stepped = true;
            stepClock.restart();

            // Sync UI counters from agent's online training
            episodeCount = upd.episodeNumber;
            stepInEpisode = upd.episodeSteps;
            cumulativeReward = upd.episodeReturn;
        }

        handleStepResult(res, actionUsed, stepped);

        drawScene();
        drawLearningCurveWindow();
    }
}

void SFMLUI::drawScene() {
    window.clear(sf::Color(30, 30, 35));
    drawGrid(window);
    drawRewardHeatmap(window);
    drawTrail(window);
    drawGoal(window, state[2], state[3]);
    drawAgent(window, state[0], state[1]);
    drawActionIndicator(window, state[0], state[1]);
    drawQValues(window);
    drawProgressBar(window);
    drawMetrics(window);
    window.display();
}

void SFMLUI::drawRewardHeatmap(sf::RenderTarget& target) {
    sf::RectangleShape cell(sf::Vector2f(static_cast<float>(cellSize), static_cast<float>(cellSize)));
    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            const bool isGoal = (x == state[2] && y == state[3]);
            double reward = isGoal ? REWARD_GOAL : REWARD_STEP;
            sf::Color c = rewardColor(reward);
            c.a = 90; // Semi-transparent overlay
            cell.setFillColor(c);
            cell.setPosition(sf::Vector2f(static_cast<float>(x * cellSize), static_cast<float>(y * cellSize)));
            target.draw(cell);
        }
    }
}

void SFMLUI::drawGrid(sf::RenderTarget& target) {
    sf::RectangleShape cell(sf::Vector2f(static_cast<float>(cellSize - 1), static_cast<float>(cellSize - 1)));
    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            cell.setPosition(sf::Vector2f(static_cast<float>(x * cellSize), static_cast<float>(y * cellSize)));
            // Checkerboard background
            bool dark = ((x + y) % 2 == 0);
            cell.setFillColor(dark ? sf::Color(60, 60, 70) : sf::Color(70, 70, 80));
            target.draw(cell);
        }
    }
}

void SFMLUI::drawTrail(sf::RenderTarget& target) {
    sf::RectangleShape cell(sf::Vector2f(static_cast<float>(cellSize - 6), static_cast<float>(cellSize - 6)));
    cell.setFillColor(sf::Color(90, 140, 255, 110));
    for (const auto& pos : trail) {
        cell.setPosition(sf::Vector2f(static_cast<float>(pos.x * cellSize + 3), static_cast<float>(pos.y * cellSize + 3)));
        target.draw(cell);
    }
}

void SFMLUI::drawAgent(sf::RenderTarget& target, int x, int y) {
    sf::CircleShape agent(static_cast<float>(cellSize) * 0.4f);
    agent.setFillColor(sf::Color(80, 200, 120));
    agent.setOutlineThickness(2);
    agent.setOutlineColor(sf::Color::White);
    float cx = x * cellSize + cellSize * 0.5f;
    float cy = y * cellSize + cellSize * 0.5f;
    agent.setOrigin(sf::Vector2f(agent.getRadius(), agent.getRadius()));
    agent.setPosition(sf::Vector2f(cx, cy));
    target.draw(agent);
}

void SFMLUI::drawGoal(sf::RenderTarget& target, int x, int y) {
    sf::RectangleShape goal(sf::Vector2f(static_cast<float>(cellSize - 10), static_cast<float>(cellSize - 10)));
    goal.setFillColor(sf::Color(220, 90, 90));
    goal.setOutlineThickness(2);
    goal.setOutlineColor(sf::Color::White);
    goal.setPosition(sf::Vector2f(static_cast<float>(x * cellSize + 5), static_cast<float>(y * cellSize + 5)));
    target.draw(goal);
}

void SFMLUI::drawActionIndicator(sf::RenderTarget& target, int x, int y) {
    const float cx = static_cast<float>(x * cellSize + cellSize / 2);
    const float cy = static_cast<float>(y * cellSize + cellSize / 2);
    const float s = static_cast<float>(cellSize) * 0.35f;

    sf::ConvexShape arrow(3);
    if (lastAction == Action::UP) {
        arrow.setPoint(0, sf::Vector2f(cx, cy - s));
        arrow.setPoint(1, sf::Vector2f(cx - s * 0.5f, cy + s * 0.4f));
        arrow.setPoint(2, sf::Vector2f(cx + s * 0.5f, cy + s * 0.4f));
    } else if (lastAction == Action::DOWN) {
        arrow.setPoint(0, sf::Vector2f(cx, cy + s));
        arrow.setPoint(1, sf::Vector2f(cx - s * 0.5f, cy - s * 0.4f));
        arrow.setPoint(2, sf::Vector2f(cx + s * 0.5f, cy - s * 0.4f));
    } else if (lastAction == Action::LEFT) {
        arrow.setPoint(0, sf::Vector2f(cx - s, cy));
        arrow.setPoint(1, sf::Vector2f(cx + s * 0.4f, cy - s * 0.5f));
        arrow.setPoint(2, sf::Vector2f(cx + s * 0.4f, cy + s * 0.5f));
    } else {
        arrow.setPoint(0, sf::Vector2f(cx + s, cy));
        arrow.setPoint(1, sf::Vector2f(cx - s * 0.4f, cy - s * 0.5f));
        arrow.setPoint(2, sf::Vector2f(cx - s * 0.4f, cy + s * 0.5f));
    }
    arrow.setFillColor(sf::Color(255, 255, 255, 180));
    target.draw(arrow);
}

void SFMLUI::drawProgressBar(sf::RenderTarget& target) {
    const float margin = 10.f;
    const float barHeight = 12.f;
    const float barWidth = static_cast<float>(window.getSize().x) - 2 * margin;
    const float progress = std::max(0.f, std::min(1.f, stepInEpisode / static_cast<float>(MAX_EPISODE_STEPS)));

    sf::RectangleShape bg(sf::Vector2f(barWidth, barHeight));
    bg.setPosition(sf::Vector2f(margin, static_cast<float>(window.getSize().y) - margin - barHeight));
    bg.setFillColor(sf::Color(60, 60, 70));
    bg.setOutlineThickness(1);
    bg.setOutlineColor(sf::Color(120, 120, 130));

    sf::RectangleShape fg(sf::Vector2f(barWidth * progress, barHeight));
    fg.setPosition(bg.getPosition());
    fg.setFillColor(sf::Color(80, 200, 120));

    target.draw(bg);
    target.draw(fg);
}

void SFMLUI::drawMetrics(sf::RenderTarget& target) {
    if (!fontLoaded) return;

    std::ostringstream ss;
    ss.setf(std::ios::fixed);
    ss.precision(2);
     ss << "Episode: " << episodeCount
         << "\nStep: " << stepInEpisode << "/" << MAX_EPISODE_STEPS
         << "\nReward (ep): " << cumulativeReward
         << "\nTraining: " << (trainingMode ? "On" : "Off")
         << "\nAction: " << actionToString(lastAction);

    sf::Text text(font, ss.str(), 14);
    text.setFillColor(sf::Color::White);
    text.setPosition(sf::Vector2f(10.f, 10.f));

    target.draw(text);
}

void SFMLUI::drawQValues(sf::RenderTarget& target) {
    if (!agent || !fontLoaded || !showQOverlay) return;

    auto q = agent->getQValues(state);
    double minQ = std::min(std::min(q[0], q[1]), std::min(q[2], q[3]));
    double maxQ = std::max(std::max(q[0], q[1]), std::max(q[2], q[3]));
    double range = (maxQ - minQ);
    if (range < 1e-9) range = 1.0;

    const float boxW = 140.f;
    const float boxH = 90.f;
    const float x0 = 10.f;
    const float y0 = 110.f;

    sf::RectangleShape bg(sf::Vector2f(boxW, boxH));
    bg.setPosition(sf::Vector2f(x0, y0));
    bg.setFillColor(sf::Color(40, 40, 50, 180));
    bg.setOutlineThickness(1);
    bg.setOutlineColor(sf::Color(120, 120, 130));
    target.draw(bg);

    const char* labels[4] = {"Up", "Down", "Left", "Right"};
    for (int i = 0; i < 4; ++i) {
        double t = (q[i] - minQ) / range; // 0..1
        sf::RectangleShape bar(sf::Vector2f(static_cast<float>(boxW - 20) * static_cast<float>(t), 14.f));
        bar.setPosition(sf::Vector2f(x0 + 10.f, y0 + 10.f + i * 20.f));
        bar.setFillColor(sf::Color(80, 200, 120));
        target.draw(bar);

        std::ostringstream ls;
        ls.setf(std::ios::fixed);
        ls.precision(2);
        ls << labels[i] << ": " << q[i];
        sf::Text txt(font, ls.str(), 12);
        txt.setFillColor(sf::Color::White);
        txt.setPosition(sf::Vector2f(x0 + 10.f, y0 + 8.f + i * 20.f));
        target.draw(txt);
    }
}

void SFMLUI::drawLearningCurveWindow() {
    if (!agent || !fontLoaded || !curveWindow.isOpen()) return;

    curveWindow.clear(sf::Color(18, 18, 24));

    const auto& rets = agent->getEpisodeReturns();
    if (rets.size() < 2) return;

    std::size_t maxPoints = std::min<std::size_t>(rets.size(), 200);
    std::size_t offset = rets.size() - maxPoints;

    double minR = rets[offset];
    double maxR = rets[offset];
    for (std::size_t i = offset; i < rets.size(); ++i) {
        minR = std::min(minR, rets[i]);
        maxR = std::max(maxR, rets[i]);
    }
    double range = (maxR - minR);
    if (range < 1e-6) range = 1.0;

    const float width = static_cast<float>(curveWindow.getSize().x) - 20.f;
    const float height = static_cast<float>(curveWindow.getSize().y) - 30.f;
    const float x0 = 10.f;
    const float y0 = 10.f;

    sf::RectangleShape bg(sf::Vector2f(width, height));
    bg.setPosition(sf::Vector2f(x0, y0));
    bg.setFillColor(sf::Color(25, 25, 35, 230));
    bg.setOutlineThickness(1);
    bg.setOutlineColor(sf::Color(120, 120, 130));
    curveWindow.draw(bg);

    sf::VertexArray curve(sf::PrimitiveType::LineStrip, maxPoints);
    for (std::size_t i = 0; i < maxPoints; ++i) {
        float t = maxPoints > 1 ? static_cast<float>(i) / static_cast<float>(maxPoints - 1) : 0.f;
        float px = x0 + 10.f + t * (width - 20.f);
        double v = rets[offset + i];
        float py = y0 + height - 20.f - static_cast<float>((v - minR) / range) * (height - 30.f);
        curve[i].position = sf::Vector2f(px, py);
        curve[i].color = sf::Color(80, 200, 120);
    }
    curveWindow.draw(curve);

    // Optional moving average to smooth the curve
    const std::size_t avgWindow = 20;
    if (maxPoints > avgWindow) {
        sf::VertexArray smooth(sf::PrimitiveType::LineStrip, maxPoints - avgWindow + 1);
        double sum = 0.0;
        for (std::size_t i = 0; i < avgWindow; ++i) {
            sum += rets[offset + i];
        }
        for (std::size_t i = avgWindow - 1; i < maxPoints; ++i) {
            double mean = sum / static_cast<double>(avgWindow);
            float t = maxPoints > 1 ? static_cast<float>(i) / static_cast<float>(maxPoints - 1) : 0.f;
            float px = x0 + 10.f + t * (width - 20.f);
            float py = y0 + height - 20.f - static_cast<float>((mean - minR) / range) * (height - 30.f);
            smooth[i - (avgWindow - 1)].position = sf::Vector2f(px, py);
            smooth[i - (avgWindow - 1)].color = sf::Color(180, 140, 255);

            if (i + 1 < maxPoints) {
                sum -= rets[offset + i - (avgWindow - 1)];
                sum += rets[offset + i + 1];
            }
        }
        curveWindow.draw(smooth);
    }

    const auto& successes = agent->getEpisodeSuccesses();
    int successWindow = static_cast<int>(std::min<std::size_t>(successes.size(), 100));
    int successSum = 0;
    for (int i = 0; i < successWindow; ++i) {
        successSum += successes[successes.size() - 1 - i];
    }
    double successRate = successWindow > 0 ? static_cast<double>(successSum) / static_cast<double>(successWindow) : 0.0;

    double meanR = 0.0;
    for (std::size_t i = offset; i < rets.size(); ++i) {
        meanR += rets[i];
    }
    meanR /= static_cast<double>(maxPoints);

    std::ostringstream label;
    label.setf(std::ios::fixed);
    label.precision(2);
        label << "Episodes (last " << maxPoints << ")"
            << "\nReturn min/avg/max: " << minR << " / "
            << meanR << " / " << maxR
          << "\nSuccess rate (last 100): " << successRate * 100.0 << "%";

    sf::Text text(font, label.str(), 12);
    text.setFillColor(sf::Color::White);
    text.setPosition(sf::Vector2f(x0 + 12.f, y0 + 12.f));
    curveWindow.draw(text);

    curveWindow.display();
}

void SFMLUI::skipEpisodes(int delta) {
    if (delta == 0) return;
    int steps = std::abs(delta);
    for (int i = 0; i < steps; ++i) {
        state = env.reset();
        trail.clear();
        trail.emplace_back(state[0], state[1]);
        stepInEpisode = 0;
        cumulativeReward = 0.0;
        if (delta > 0) episodeCount++;
        else episodeCount = std::max(1, episodeCount - 1);
    }
}

void SFMLUI::handleStepResult(const StepResult& res, Action action, bool stepped) {
    if (!stepped) return;

    state = res.state;
    lastAction = action;
    stepInEpisode++;
    cumulativeReward += res.reward;

    trail.emplace_back(state[0], state[1]);
    if (trail.size() > maxTrail) {
        trail.erase(trail.begin());
    }

    if (res.done) {
        std::cout << "Episode done. Reward: " << res.reward << std::endl;
        episodeCount++;
        stepInEpisode = 0;
        cumulativeReward = 0.0;
        trail.clear();
        state = env.reset();
        trail.emplace_back(state[0], state[1]);
    }
}

std::string SFMLUI::actionToString(Action a) {
    switch (a) {
        case Action::UP: return "Up";
        case Action::DOWN: return "Down";
        case Action::LEFT: return "Left";
        case Action::RIGHT: return "Right";
        default: return "?";
    }
}

sf::Color SFMLUI::rewardColor(double reward) {
    const double minR = REWARD_STEP;
    const double maxR = REWARD_GOAL;
    double t = (reward - minR) / (maxR - minR);
    if (t < 0.0) t = 0.0; else if (t > 1.0) t = 1.0;
    const std::uint8_t r = static_cast<std::uint8_t>(255 * (1.0 - t));
    const std::uint8_t g = static_cast<std::uint8_t>(255 * t);
    return {r, g, static_cast<std::uint8_t>(30)};
}
