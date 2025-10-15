#include "../Components/DestroyComponent.hpp"

void DestroySystem::call_system(registry &r)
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
                auto &isPlayer = computers[j];

                if (lifes.has(j) && computers.has(j) && i != j) {
                    if (pos.has(i) && pos.has(j) && abs(pos[i].x - pos[j].x) < 10 && abs(pos[i].y - pos[j].y) < 10) {
                        life.setLives(life.getLives() - 1);
                        r.kill_entity(i);
                        if (life.getLives() <= 0)
                            r.kill_entity(j);
                    }
                }
                if (lifes.has(j) && !computers.has(j) && i != j) {
                    if (pos.has(i) && pos.has(j) && abs(pos[i].x - pos[j].x) < 10 && abs(pos[i].y - pos[j].y) < 10) {
                        life.setLives(life.getLives() - 1);
                        r.kill_entity(i);
                        if (life.getLives() <= 0)
                            r.kill_entity(j);
                    }
                }
            }
        }
        if (fires.has(i) && !computers.has(i)) {
        }
    }

}

extern "C" {
    void* create_destroy_system() {
        return new DestroySystem();
    }
    
    void destroy_destroy_system(void* system) {
        delete static_cast<DestroySystem*>(system);
    }

    void destroy_system_update(void* system, void* registry_ptr) {
        auto* destroy_sys = static_cast<DestroySystem*>(system);
        auto* reg = static_cast<registry*>(registry_ptr);
        destroy_sys->call_system(*reg);
    }
}
