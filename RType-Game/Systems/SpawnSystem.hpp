#pragma once
#include "GameEngine/Registry/Registry.hpp"

class SpawnSystem {
public:
    explicit SpawnSystem(registry &r) : _r(r) {}
    void update(float /*dt*/) { /* optional spawn handled elsewhere */ }
private:
    registry &_r;
};
