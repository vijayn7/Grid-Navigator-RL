#include <iostream>
#include "Player.h"
#include "World.h"
#include "AgentInterface.h"
#include "QLearningAgent.h"
#include "SFMLUI.h"

int main() {
    Player player;
    World world(player);
    AgentInterface env(world);
    QLearningAgent agent(env);
    SFMLUI ui(env, &agent);
    ui.run();

    return 0;
}
