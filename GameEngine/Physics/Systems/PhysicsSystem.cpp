#pragma once

#include "PhysicsSystem.h"
#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "../Components/Physics.hpp"
#include "../Components/Movement.hpp"
#include <algorithm>

class PhysicsSystem {
    public:
        void update(registry &r, float deltaTime) {
            // 1. Appliquer les forces (gravité) pour modifier la vélocité.
            // 2. Mettre à jour les positions en fonction de la vélocité.
            // 3. Appliquer les contraintes (limites) pour corriger les positions.
            applyGravity(r, deltaTime);
            updateMovement(r, deltaTime);
        }

    private:
        /**
         * @brief Applique la force de gravité aux entités concernées.
         */
        void applyGravity(registry &r, float deltaTime);
        /**
         * @brief Met à jour la position de toutes les entités mobiles.
         */
        void updateMovement(registry &r, float deltaTime);
        /**
         * @brief Applique une règle de comportement de limite à une entité.
         */
        void handleBoundary(PositionComponent &pos, VelocityComponent &vel, BoundaryComponent &bound);
};