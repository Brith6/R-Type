#pragma once

#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

/**
 * @class PhysicsSystem
 * @brief Gère la physique des entités dans le registre.
 * 
 * Cette classe applique les mises à jour de rotation, de gravité et de mouvement
 * aux entités qui possèdent les composants nécessaires.
 */
class PhysicsSystem {
    public:
        void update(registry &r, float deltaTime);

    private:
        void applyGravity(registry &r, float deltaTime);
        void updateMovement(registry &r, float deltaTime);
        void updateRotation(registry &r, float deltaTime);
        void handleBoundary(PositionComponent &pos, VelocityComponent &vel, BoundaryComponent &bound);
};