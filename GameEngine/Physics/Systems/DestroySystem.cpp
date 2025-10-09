#include "../Components/DestroyComponent.hpp"

void DestroySystem::call_system(registry &r, float deltaTime)
{
    auto &lifes = r.get_components<LifeComponent>();
    auto const &fires = r.get_components<FireComponent>();
    auto const &computers = r.get_components<ComputerComponent>();
    auto const &pos = r.get_components<PositionComponent>();

    for (size_t i = 0; i < fires.size() && i < pos.size(); i++) {
        auto &fire = fires[i];
        auto &isEnenemy = computers[i];
        if (fires.has(i) && computers.has(i)) {
            for (size_t j = 0; j < lifes.size() && j < pos.size(); j++) {
                auto &life = lifes[j];
                // check if j is player or enemy if true is ennemy else he is player
                auto &isPlayer = computers[j];

                // Effect of ennemy projectile to Ennemy
                if (lifes.has(j) && computers.has(j) && i != j) {
                    if (pos.has(i) && pos.has(j) && abs(pos[i].x - pos[j].x) < 10 && abs(pos[i].y - pos[j].y) < 10) {
                        life.setLives(life.getLives() - 1);
                        r.kill_entity(i);
                        if (life.getLives() <= 0)
                            r.kill_entity(j);
                    }
                }
                // E
                if (lifes.has(j) && !computers.has(j) && i != j) {
                    if (pos.has(i) && pos.has(j) && abs(pos[i].x - pos[j].x) < 10 && abs(pos[i].y - pos[j].y) < 10) {
                        life.setLives(life.getLives() - 1);
                        r.kill_entity(i);
                        if (life.getLives() <= 0)
                            r.kill_entity(j);
                    }
                }
            }
            // Effect of ennemy projectile to Player
        }
        if (fires.has(i) && !computers.has(i)) {
            //  Effect of player projectile to Enemy
        }
    }

}
