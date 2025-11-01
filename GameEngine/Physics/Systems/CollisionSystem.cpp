#include "CollisionSystem.hpp"

CollisionSystem::CollisionSystem(registry& reg)
    : _registry(reg)
    , _player_radius(32.0f)
    , _enemy_radius(32.0f)
    , _bullet_radius(8.0f)
{
    std::cout << "[COLLISION_SYSTEM]: Initialized" << std::endl;
}

bool CollisionSystem::isEnemy(size_t entity) const {
    // Dans mon cas l'enemie à deux principales Health + Damage mais n'a pas  Controllable qui lui differencie d'un jouer 
    auto health = _registry.get_components<HealthComponent>();
    auto damage = _registry.get_components<DamageComponent>();
    auto controllable = _registry.get_components<ControllableComponent>();
    
    return (health.has(entity) && damage.has(entity) && !controllable.has(entity));
}

bool CollisionSystem::isBullet(size_t entity) const
{
    // Dans mon cas les musiles à deux principales Velocity + Damage mais n'a pas Health qui lui differencie d'un enemie par exemple
    auto velocity = _registry.get_components<VelocityComponent>();
    auto damage = _registry.get_components<DamageComponent>();
    auto health = _registry.get_components<HealthComponent>();
    return (velocity.has(entity) && damage.has(entity) && health.has(entity));
}

bool CollisionSystem::isPlayer(size_t entity) const
{
    auto controllable = _registry.get_components<ControllableComponent>();
    return controllable.has(entity);
}

float CollisionSystem::getRadius(size_t entity) const
{
    if (isPlayer(entity)) {
        return this->_player_radius;
    }
    if (isEnemy(entity)) {
        return this->_enemy_radius;
    }
    if ((isBullet)(entity)) {
        return this->_bullet_radius;
    }
}

float CollisionSystem::distance(const PositionComponent &a, const PositionComponent &b) const
{
    float dx = a.x - b.x;
    float dy = a.y -b.y;
    return std::sqrt(dx * dx + dy * dy);
}

void CollisionSystem::handleCollision(size_t entity1, size_t entity2)
{
    auto &damage = _registry.get_components<DamageComponent>();
    auto &health = _registry.get_components<HealthComponent>();
    if (damage.has(entity2) && health.has(entity1)) {
        health[entity1].hp -= damage[entity2].amount;
    }
    if (damage.has(entity1) && health.has(entity2)) {
        health[entity2].hp -= damage[entity1].amount;
    }
    if (isBullet(entity1)) {
        this->_registry.kill_entity(entity1);
    }
    if (isBullet(entity2)) {
        this->_registry.kill_entity(entity2);
    }
    if (health.has(entity1) && health[entity1].hp <= 0) {
        this->_registry.kill_entity(entity1);
    }
    if (health.has(entity2) && health[entity2].hp <= 0) {
        this->_registry.kill_entity(entity2);
    }
}

void CollisionSystem::update()
{
    std::vector<size_t> alive_entities;
    auto &positions = this->_registry.get_components<PositionComponent>();
    auto &Health = this->_registry.get_components<HealthComponent>();

    for (size_t i = 0; i < positions.size(); i++) {
        if (Health.has(i) || this->isBullet(i)) {
            alive_entities.push_back(i);
        }
    }
    for(size_t i = 0; i < alive_entities.size(); i++) {
        size_t entity1 = alive_entities[i];
        for (size_t j = i + 1; j < alive_entities.size(); j++) {
            size_t entity2 = alive_entities[j];
            float dist = this->distance(positions[entity1], positions[entity2]);
            float minDist = this->getRadius(entity1) + this->getRadius(entity2);
            if (dist < minDist) {
                handleCollision(entity1, entity2);
            }
        }
    }
}

extern "C" {
    void* create_collision_system(void* registry_ptr) {
        auto *reg = static_cast<registry*>(registry_ptr);
        return new CollisionSystem(*reg);
    }
    
    void destroy_collision_system(void* system) {
        delete static_cast<CollideSystem*>(system);
    }
    
    void collision_update_system(void* system) {
        if (!system) {
            return;
        }
        auto collision_sys = static_cast<CollisionSystem*>(system);
        collision_sys->update();
    }
}