#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "Physics.hpp"
#include "Movement.hpp"
#include <algorithm>

#ifndef COLLIDER_HPP_
    #define COLLIDER_HPP_

struct ColliderComponent {
    float width;
    float height;
};

struct DamageComponent {
    int amount;
};

struct HealthComponent {
    int hp;
};

// Cooldown pour éviter les collisions multiples (dégâts répétés chaque frame)
struct CollisionCooldownComponent {
    float timer;  // Temps restant avant de pouvoir recollisionner
    float duration;  // Durée totale du cooldown (ex: 1.0 seconde)
};

class CollideSystem {
    public:
        CollideSystem() = default;
        ~CollideSystem() = default;
        bool checkCollision(PositionComponent aPos, ColliderComponent aCol, PositionComponent bPos, ColliderComponent bCol);
        void collision_system(registry& r);
};

#endif