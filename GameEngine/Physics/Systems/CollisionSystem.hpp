#include "../../Registry/Registry.hpp"
#include "../Components/Collider.hpp"
#include <cmath>
#include <iostream>

class CollisionSystem
{
    public:
        CollisionSystem(registry &reg);
        ~CollisionSystem() = default;
        
        void update(float deltaTime = 0.016f);  // deltaTime avec valeur par défaut
        void setPlayerRadius(float radius) { _player_radius = radius; }
        void setEnemyRadius(float radius) { _enemy_radius = radius; }
        void setBulletRadius(float radius) { _bullet_radius = radius; }
        
    private:
        registry& _registry;
        float _player_radius;
        float _enemy_radius;
        float _bullet_radius;
        
        bool isPlayer(size_t entity) const;
        bool isEnemy(size_t entity) const;
        bool isBullet(size_t entity) const;
        float getRadius(size_t entity) const;
        float distance(const PositionComponent& a, const PositionComponent& b) const;
        void handleCollision(size_t entity1, size_t entity2);
        void handleCollisionDeferred(size_t entity1, size_t entity2, std::vector<size_t>& destroy_queue);
};
