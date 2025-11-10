#include "CollisionSystem.hpp"
#include "../../../RType-Game/Components/BulletOwner.hpp"
#include "../../../RType-Game/Components/Controllable.hpp"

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
    auto controllable = _registry.get_components<Controllable>();
    
    return (health.has(entity) && damage.has(entity) && !controllable.has(entity));
}

bool CollisionSystem::isBullet(size_t entity) const
{
    // Bullets have Velocity + Damage but NO Health (enemies have Health)
    auto velocity = _registry.get_components<VelocityComponent>();
    auto damage = _registry.get_components<DamageComponent>();
    auto health = _registry.get_components<HealthComponent>();
    return (velocity.has(entity) && damage.has(entity) && !health.has(entity));
}

bool CollisionSystem::isPlayer(size_t entity) const
{
    auto controllable = _registry.get_components<Controllable>();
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
    auto &controllable = _registry.get_components<Controllable>();
    auto &bulletOwner = _registry.get_components<BulletOwner>();
    
    // Check for friendly fire prevention
    // If entity1 is a bullet with an owner and entity2 is a player
    if (bulletOwner.has(entity1) && controllable.has(entity2)) {
        uint8_t bullet_owner_id = bulletOwner[entity1].player_id;
        uint8_t player_id = controllable[entity2].playerId;
        
        // Don't damage if bullet belongs to this player (friendly fire off)
        if (bullet_owner_id == player_id) {
            // Just ignore the collision - let the bullet pass through
            return;
        }
    }
    
    // Same check but reversed (entity2 is bullet, entity1 is player)
    if (bulletOwner.has(entity2) && controllable.has(entity1)) {
        uint8_t bullet_owner_id = bulletOwner[entity2].player_id;
        uint8_t player_id = controllable[entity1].playerId;
        
        if (bullet_owner_id == player_id) {
            // Just ignore the collision - let the bullet pass through
            return;
        }
    }
    
    // Normal collision damage
    if (damage.has(entity2) && health.has(entity1)) {
        health[entity1].hp -= damage[entity2].amount;
        std::cout << "[COLLISION] Entity " << entity1 << " hit by " << entity2 
                  << " (-" << damage[entity2].amount << " HP)" << std::endl;
    }
    if (damage.has(entity1) && health.has(entity2)) {
        health[entity2].hp -= damage[entity1].amount;
        std::cout << "[COLLISION] Entity " << entity2 << " hit by " << entity1 
                  << " (-" << damage[entity1].amount << " HP)" << std::endl;
    }
    
    // Destroy bullets on impact
    if (isBullet(entity1)) {
        this->_registry.kill_entity(entity1);
    }
    if (isBullet(entity2)) {
        this->_registry.kill_entity(entity2);
    }
    
    // Destroy entities with 0 or less HP
    if (health.has(entity1) && health[entity1].hp <= 0) {
        this->_registry.kill_entity(entity1);
    }
    if (health.has(entity2) && health[entity2].hp <= 0) {
        this->_registry.kill_entity(entity2);
    }
}

void CollisionSystem::handleCollisionDeferred(size_t entity1, size_t entity2, std::vector<size_t>& destroy_queue)
{
    auto& health = this->_registry.get_components<HealthComponent>();
    auto& damage = this->_registry.get_components<DamageComponent>();
    auto& bulletOwner = this->_registry.get_components<BulletOwner>();
    auto& controllable = this->_registry.get_components<Controllable>();
    auto& cooldowns = this->_registry.get_components<CollisionCooldownComponent>();
    
    // PREVENT PLAYER VS PLAYER COLLISION DAMAGE
    // If both entities are players, ignore the collision completely
    if (controllable.has(entity1) && controllable.has(entity2)) {
        // Both are players - no PvP damage allowed
        return;
    }
    
    // NO PVP: Player bullets NEVER damage ANY player (friendly or not)
    // Check if entity1 is a player bullet and entity2 is ANY player
    if (bulletOwner.has(entity1) && controllable.has(entity2)) {
        // entity1 is a bullet, entity2 is a player
        // Check if bullet is from a player (owner_id != 255)
        uint8_t bullet_owner_id = bulletOwner[entity1].player_id;
        if (bullet_owner_id != 255) {
            // This is a player bullet - it should NOT damage ANY player
            std::cout << "[COLLISION] Player bullet passes through player - no PvP" << std::endl;
            return;
        }
    }
    
    // Same check but reversed (entity2 is bullet, entity1 is player)
    if (bulletOwner.has(entity2) && controllable.has(entity1)) {
        // entity2 is a bullet, entity1 is a player
        uint8_t bullet_owner_id = bulletOwner[entity2].player_id;
        if (bullet_owner_id != 255) {
            // This is a player bullet - it should NOT damage ANY player
            std::cout << "[COLLISION] Player bullet passes through player - no PvP" << std::endl;
            return;
        }
    }
    
    // CHECK COOLDOWN: Ne pas appliquer de dégâts si en cooldown
    // entity1 hitting entity2
    if (damage.has(entity1) && health.has(entity2)) {
        // Check if entity2 has a cooldown active
        if (cooldowns.has(entity2) && cooldowns[entity2].timer > 0.0f) {
            std::cout << "[COLLISION] Entity " << entity2 << " is immune (cooldown: " 
                      << cooldowns[entity2].timer << "s)" << std::endl;
        } else {
            // Apply damage
            health[entity2].hp -= damage[entity1].amount;
            std::cout << "[COLLISION] Entity " << entity2 << " hit by " << entity1 
                      << " (-" << damage[entity1].amount << " HP, now " << health[entity2].hp << " HP)" << std::endl;
            
            // DÉTRUIRE l'ennemi qui touche le joueur
            if (isEnemy(entity1) && controllable.has(entity2)) {
                std::cout << "[COLLISION] Enemy " << entity1 << " destroyed after hitting player" << std::endl;
                destroy_queue.push_back(entity1);
            }
            
            // Add/reset cooldown (0.5 seconde d'immunité pour les joueurs)
            if (!cooldowns.has(entity2)) {
                _registry.emplace_component<CollisionCooldownComponent>(entity2, CollisionCooldownComponent{0.5f, 0.5f});
            } else {
                cooldowns[entity2].timer = cooldowns[entity2].duration;
            }
        }
    }
    
    // entity2 hitting entity1
    if (damage.has(entity2) && health.has(entity1)) {
        // Check if entity1 has a cooldown active
        if (cooldowns.has(entity1) && cooldowns[entity1].timer > 0.0f) {
            std::cout << "[COLLISION] Entity " << entity1 << " is immune (cooldown: " 
                      << cooldowns[entity1].timer << "s)" << std::endl;
        } else {
            // Apply damage
            health[entity1].hp -= damage[entity2].amount;
            std::cout << "[COLLISION] Entity " << entity1 << " hit by " << entity2 
                      << " (-" << damage[entity2].amount << " HP, now " << health[entity1].hp << " HP)" << std::endl;
            
            // DÉTRUIRE l'ennemi qui touche le joueur
            if (isEnemy(entity2) && controllable.has(entity1)) {
                std::cout << "[COLLISION] Enemy " << entity2 << " destroyed after hitting player" << std::endl;
                destroy_queue.push_back(entity2);
            }
            
            // Add/reset cooldown (0.5 seconde d'immunité pour les joueurs)
            if (!cooldowns.has(entity1)) {
                _registry.emplace_component<CollisionCooldownComponent>(entity1, CollisionCooldownComponent{0.5f, 0.5f});
            } else {
                cooldowns[entity1].timer = cooldowns[entity1].duration;
            }
        }
    }
    
    // Queue bullets for destruction (don't destroy yet!)
    if (isBullet(entity1)) {
        destroy_queue.push_back(entity1);
    }
    if (isBullet(entity2)) {
        destroy_queue.push_back(entity2);
    }
    
    // Queue entities with 0 or less HP for destruction
    if (health.has(entity1) && health[entity1].hp <= 0) {
        destroy_queue.push_back(entity1);
    }
    if (health.has(entity2) && health[entity2].hp <= 0) {
        destroy_queue.push_back(entity2);
    }
}

void CollisionSystem::update(float deltaTime)
{
    std::cerr << "[DEBUG] CollisionSystem::update() ENTRY" << std::endl;
    std::cerr.flush();
    
    // Update cooldowns first
    auto& cooldowns = this->_registry.get_components<CollisionCooldownComponent>();
    
    for (size_t i = 0; i < cooldowns.size(); i++) {
        if (cooldowns.has(i)) {
            cooldowns[i].timer -= deltaTime;
            if (cooldowns[i].timer < 0.0f) {
                cooldowns[i].timer = 0.0f;
            }
        }
    }
    
    std::vector<size_t> alive_entities;
    std::vector<size_t> entities_to_destroy;  // Queue for destruction
    
    std::cerr << "[DEBUG] About to get PositionComponent" << std::endl;
    std::cerr.flush();
    auto &positions = this->_registry.get_components<PositionComponent>();
    
    std::cerr << "[DEBUG] About to get HealthComponent" << std::endl;
    std::cerr.flush();
    auto &Health = this->_registry.get_components<HealthComponent>();

    std::cerr << "[DEBUG] Got components, positions.size()=" << positions.size() << std::endl;
    std::cerr.flush();

    for (size_t i = 0; i < positions.size(); i++) {
        if (Health.has(i) || this->isBullet(i)) {
            alive_entities.push_back(i);
        }
    }
    for(size_t i = 0; i < alive_entities.size(); i++) {
        size_t entity1 = alive_entities[i];
        for (size_t j = i + 1; j < alive_entities.size(); j++) {
            size_t entity2 = alive_entities[j];
            
            // Skip friendly fire detection BEFORE distance check (performance)
            auto &bulletOwner = _registry.get_components<BulletOwner>();
            auto &controllable = _registry.get_components<Controllable>();
            
            // Check if entity1 is a bullet owned by entity2 (player)
            if (bulletOwner.has(entity1) && controllable.has(entity2)) {
                if (bulletOwner[entity1].player_id == controllable[entity2].playerId) {
                    continue;  // Skip this collision pair entirely
                }
            }
            
            // Check if entity2 is a bullet owned by entity1 (player)
            if (bulletOwner.has(entity2) && controllable.has(entity1)) {
                if (bulletOwner[entity2].player_id == controllable[entity1].playerId) {
                    continue;  // Skip this collision pair entirely
                }
            }
            
            // Now check distance
            float dist = this->distance(positions[entity1], positions[entity2]);
            float minDist = this->getRadius(entity1) + this->getRadius(entity2);
            if (dist < minDist) {
                // Handle collision but DON'T destroy yet - just queue for destruction
                handleCollisionDeferred(entity1, entity2, entities_to_destroy);
            }
        }
    }
    
    // NOW destroy all queued entities AFTER iteration is complete
    for (size_t entity : entities_to_destroy) {
        this->_registry.kill_entity(entity);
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
    
    void collision_update_system(void* system, float deltaTime) {
        if (!system) {
            return;
        }
        auto collision_sys = static_cast<CollisionSystem*>(system);
        collision_sys->update(deltaTime);
    }
}