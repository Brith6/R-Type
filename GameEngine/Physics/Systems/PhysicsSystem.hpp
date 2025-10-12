#pragma once

#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

class PhysicsSystem {
    public:
        void update(registry &r, float deltaTime);

    private:
        void applyGravity(registry &r, float deltaTime);
        void updateMovement(registry &r, float deltaTime);
        void updateRotation(registry &r, float deltaTime);
        void handleBoundary(PositionComponent &pos, VelocityComponent &vel, BoundaryComponent &bound);
};