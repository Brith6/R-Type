#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include "Physics.hpp"
#include "Movement.hpp"
#include <algorithm>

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

struct AccelerationComponent {
    float ax;
    float ay;
};


class CollideSystem {
    public:
        CollideSystem() = default;
        ~CollideSystem() = default;
        bool checkCollision(PositionComponent aPos, ColliderComponent aCol, PositionComponent bPos, ColliderComponent bCol);
        void collision_system(registry& r);
};


