#include "PlayingState.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../../GameEngine/Physics/Components/Movement.hpp"
#include "../../GameEngine/Physics/Components/Physics.hpp"
#include "../../GameEngine/Physics/Components/Collider.hpp"
#include "../../RType-Game/Components/Player.hpp"
#include "../../RType-Game/Components/Enemy.hpp"
#include "../../RType-Game/Components/Projectile.hpp"
#include "../../RType-Game/Components/Tag.hpp"
#include "../../GameEngine/Graphic/Systems/InputManager.hpp"
#include "../../GameEngine/Registry/View.hpp"
#include <iostream>
#include <algorithm>

PlayingState::PlayingState(registry& reg, graphics::IGraphicsBackend* backend)
    : _registry(reg), _backend(backend), _nextState(GameState::PLAYING),
      _spawnTimer(0.f), _spawnInterval(2.f), _shootTimer(0.f), 
      _shootCooldown(0.3f), _score(0), _gameOver(false),
      _physicsSystem(nullptr), _collisionSystem(nullptr),
      _physicsHandle(nullptr), _collisionHandle(nullptr) {
    
    std::random_device rd;
    _rng.seed(rd());
}

void PlayingState::loadPhysicsSystems() {
    std::cout << "[PlayingState] Loading physics systems..." << std::endl;
    
    _physicsHandle = dlopen("./LibEngine/Systems/physics_system.so", RTLD_NOW);
    if (!_physicsHandle) {
        std::cerr << "[PlayingState] Failed to load physics_system.so: " << dlerror() << std::endl;
        return;
    }
    
    auto create_physics = (void*(*)())dlsym(_physicsHandle, "create_physics_system");
    if (create_physics) {
        _physicsSystem = create_physics();
        std::cout << "[PlayingState] Physics system loaded" << std::endl;
    } else {
        std::cerr << "[PlayingState] create_physics_system not found" << std::endl;
    }
    
    _collisionHandle = dlopen("./LibEngine/Systems/collision_system.so", RTLD_NOW);
    if (!_collisionHandle) {
        std::cerr << "[PlayingState] Failed to load collision_system.so: " << dlerror() << std::endl;
        return;
    }
    
    auto create_collision = (void*(*)())dlsym(_collisionHandle, "create_collision_system");
    if (create_collision) {
        _collisionSystem = create_collision();
        std::cout << "[PlayingState] Collision system loaded" << std::endl;
    } else {
        std::cerr << "[PlayingState] create_collision_system not found" << std::endl;
    }
}

void PlayingState::unloadPhysicsSystems() {
    std::cout << "[PlayingState] Unloading physics systems..." << std::endl;
    
    if (_physicsSystem && _physicsHandle) {
        auto destroy_physics = (void(*)(void*))dlsym(_physicsHandle, "destroy_physics_system");
        if (destroy_physics) destroy_physics(_physicsSystem);
        dlclose(_physicsHandle);
        _physicsSystem = nullptr;
        _physicsHandle = nullptr;
    }
    
    if (_collisionSystem && _collisionHandle) {
        auto destroy_collision = (void(*)(void*))dlsym(_collisionHandle, "destroy_collision_system");
        if (destroy_collision) destroy_collision(_collisionSystem);
        dlclose(_collisionHandle);
        _collisionSystem = nullptr;
        _collisionHandle = nullptr;
    }
}

void PlayingState::createPlayer() {
    std::cout << "[PlayingState] Creating player..." << std::endl;
    
    _playerEntity = _registry.spawn_entity();
    
    // Transform pour le rendu
    _registry.emplace_component<component::transform>(
        _playerEntity, 100.f, 300.f, 0.f, 1.0f, 1.0f
    );
    
    // Drawable
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Ship/ship_1.png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.hasTextureRect = true;
    drawable.textureRect.x = 0;
    drawable.textureRect.y = 0;
    drawable.textureRect.width = 32;
    drawable.textureRect.height = 32;
    drawable.isAnimated = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _registry.emplace_component<component::Drawable>(_playerEntity, drawable);
    
    // Composants physiques (utilisés par PhysicsSystem)
    _registry.emplace_component<PositionComponent>(_playerEntity, PositionComponent{100.f, 300.f});
    _registry.emplace_component<VelocityComponent>(_playerEntity, VelocityComponent{0.f, 0.f});
    
    // Collision (utilisé par CollisionSystem)
    _registry.emplace_component<ColliderComponent>(_playerEntity, ColliderComponent{32.f, 32.f});
    _registry.emplace_component<HealthComponent>(_playerEntity, HealthComponent{3});
    
    // Tags
    _registry.emplace_component<game::PlayerTag>(_playerEntity);
    
    // Boundaries (utilisé par PhysicsSystem)
    BoundaryComponent bounds;
    bounds.minX = 0.f;
    bounds.maxX = 768.f;
    bounds.minY = 0.f;
    bounds.maxY = 568.f;
    bounds.behavior = BoundaryBehavior::STOP;
    _registry.emplace_component<BoundaryComponent>(_playerEntity, bounds);
    
    // Rigidbody KINEMATIC pour éviter la gravité et friction
    _registry.emplace_component<RigidbodyComponent>(_playerEntity, RigidbodyComponent{PhysicsType::KINEMATIC});
}

void PlayingState::createBackground() {
    _backgroundEntity = _registry.spawn_entity();
    _registry.emplace_component<component::transform>(_backgroundEntity, 0.f, 0.f, 0.f, 1.f, 1.f);
    
    component::Drawable bg;
    bg.texturePath = "Assets/Textures/Background/bg-stars.png";
    bg.tint = {255, 255, 255, 255};
    bg.visible = true;
    bg.layer = 0;
    bg.isAnimated = false;
    bg.hasTextureRect = false;
    bg.originX = 0.f;
    bg.originY = 0.f;
    bg.flipHorizontal = false;
    bg.flipVertical = false;
    _registry.emplace_component<component::Drawable>(_backgroundEntity, bg);
}

void PlayingState::spawnEnemy() {
    auto enemy = _registry.spawn_entity();
    
    std::uniform_real_distribution<float> yDist(50.f, 550.f);
    std::uniform_int_distribution<int> enemyTypeDist(1, 4);
    
    float yPos = yDist(_rng);
    int enemyType = enemyTypeDist(_rng);
    
    // Transform - Spawn du côté droit de l'écran
    _registry.emplace_component<component::transform>(enemy, 1200.f, yPos, 0.f, 1.0f, 1.0f);
    
    // Drawable
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Enemy/enemy_" + std::to_string(enemyType) + ".png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.hasTextureRect = true;
    drawable.textureRect.x = 0;
    drawable.textureRect.y = 0;
    drawable.textureRect.width = 32;
    drawable.textureRect.height = 32;
    drawable.isAnimated = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _registry.emplace_component<component::Drawable>(enemy, drawable);
    
    // Physique (PhysicsSystem s'en occupe automatiquement)
    _registry.emplace_component<PositionComponent>(enemy, PositionComponent{1200.f, yPos});
    _registry.emplace_component<VelocityComponent>(enemy, VelocityComponent{-100.f, 0.f});
    
    // Collision
    _registry.emplace_component<ColliderComponent>(enemy, ColliderComponent{30.f, 30.f});
    _registry.emplace_component<HealthComponent>(enemy, HealthComponent{1});
    _registry.emplace_component<DamageComponent>(enemy, DamageComponent{1});
    
    // Tags
    _registry.emplace_component<game::EnemyTag>(enemy);
    
    // Boundaries - Disparaît après sortie complète de l'écran
    BoundaryComponent bounds;
    bounds.minX = -50.f;
    bounds.maxX = 1250.f;
    bounds.minY = 0.f;
    bounds.maxY = 800.f;
    bounds.behavior = BoundaryBehavior::DIE;
    _registry.emplace_component<BoundaryComponent>(enemy, bounds);
    
    // Rigidbody DYNAMIC
    _registry.emplace_component<RigidbodyComponent>(enemy, RigidbodyComponent{PhysicsType::DYNAMIC});
}

void PlayingState::spawnProjectile() {
    auto* playerTransform = _registry.get_components<component::transform>().get_ptr(_playerEntity);
    if (!playerTransform) return;
    
    auto projectile = _registry.spawn_entity();
    
    float projX = playerTransform->_x + 34.f;
    float projY = playerTransform->_y + 20.f;
    
    // Transform
    _registry.emplace_component<component::transform>(projectile, projX, projY, 0.f, 1.f, 1.f);
    
    // Drawable
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Bullet/bullet_1.png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.isAnimated = false;
    drawable.hasTextureRect = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _registry.emplace_component<component::Drawable>(projectile, drawable);
    
    // Physique (PhysicsSystem déplace automatiquement) - vitesse augmentée
    _registry.emplace_component<PositionComponent>(projectile, PositionComponent{projX, projY});
    _registry.emplace_component<VelocityComponent>(projectile, VelocityComponent{800.f, 0.f});
    
    // Collision
    _registry.emplace_component<ColliderComponent>(projectile, ColliderComponent{10.f, 5.f});
    _registry.emplace_component<DamageComponent>(projectile, DamageComponent{1});
    
    // Tags
    _registry.emplace_component<game::ProjectileTag>(projectile);
    
    // Boundaries - Disparaît après sortie complète de l'écran
    BoundaryComponent bounds;
    bounds.minX = -50.f;
    bounds.maxX = 1250.f;
    bounds.minY = 0.f;
    bounds.maxY = 800.f;
    bounds.behavior = BoundaryBehavior::DIE;
    _registry.emplace_component<BoundaryComponent>(projectile, bounds);
    
    // Rigidbody DYNAMIC
    _registry.emplace_component<RigidbodyComponent>(projectile, RigidbodyComponent{PhysicsType::DYNAMIC});
}

void PlayingState::updatePlayer(float deltaTime) {
    auto* velocity = _registry.get_components<VelocityComponent>().get_ptr(_playerEntity);
    if (!velocity) return;
    
    input::InputManager& inputMgr = input::InputManager::getInstance();
    
    float speed = 300.f;
    velocity->vx = 0.f;
    velocity->vy = 0.f;
    
    // Contrôles - on modifie juste la vélocité, PhysicsSystem s'occupe du déplacement
    if (inputMgr.isActionPressed("MoveUp")) velocity->vy = -speed;
    if (inputMgr.isActionPressed("MoveDown")) velocity->vy = speed;
    if (inputMgr.isActionPressed("MoveLeft")) velocity->vx = -speed;
    if (inputMgr.isActionPressed("MoveRight")) velocity->vx = speed;
    
    // Tir
    _shootTimer -= deltaTime;
    bool shootPressed = inputMgr.isActionPressed("Shoot") || 
                       inputMgr.isMouseButtonPressed(input::MouseButton::Left);
    if (shootPressed && _shootTimer <= 0.f) {
        spawnProjectile();
        _shootTimer = _shootCooldown;
    }
    
    // Pause
    if (inputMgr.isActionJustPressed("Pause")) {
        _nextState = GameState::MENU;
    }
}

void PlayingState::syncTransforms() {
    // Synchronise Position -> Transform pour le rendu
    view<PositionComponent, component::transform> syncView(_registry);
    
    for (auto entity : syncView) {
        auto* pos = _registry.get_components<PositionComponent>().get_ptr(entity);
        auto* transform = _registry.get_components<component::transform>().get_ptr(entity);
        
        if (pos && transform) {
            transform->_x = pos->x;
            transform->_y = pos->y;
        }
    }
}

void PlayingState::checkGameOver() {
    // Vérifie si le joueur existe toujours
    auto& healths = _registry.get_components<HealthComponent>();
    
    if (!healths.has(_playerEntity)) {
        // Le joueur a été détruit
        _gameOver = true;
        std::cout << "[PlayingState] GAME OVER! Final Score: " << _score << std::endl;
        cleanup();
        _nextState = GameState::MENU;
        return;
    }
    
    // Vérifie la vie du joueur
    auto* health = healths.get_ptr(_playerEntity);
    if (health && health->hp <= 0) {
        _gameOver = true;
        std::cout << "[PlayingState] GAME OVER! Final Score: " << _score << std::endl;
        cleanup();
        _nextState = GameState::MENU;
    }
}

void PlayingState::updateScore() {
    // Compte les ennemis vivants
    view<game::EnemyTag, HealthComponent> enemyView(_registry);
    static size_t lastEnemyCount = 0;
    size_t currentEnemyCount = 0;
    
    for (auto entity : enemyView) {
        (void)entity;
        currentEnemyCount++;
    }
    
    // Si des ennemis ont disparu, on ajoute au score
    if (currentEnemyCount < lastEnemyCount) {
        size_t destroyed = lastEnemyCount - currentEnemyCount;
        _score += destroyed * 100;
        std::cout << "[PlayingState] Enemy destroyed! Score: " << _score << std::endl;
    }
    
    lastEnemyCount = currentEnemyCount;
}

void PlayingState::cleanup() {
    std::cout << "[PlayingState] Cleaning up..." << std::endl;
    
    // Détruire tous les ennemis
    view<game::EnemyTag> enemyView(_registry);
    std::vector<registry::entity_t> entitiesToKill;
    for (auto entity : enemyView) {
        entitiesToKill.push_back(entity);
    }
    for (auto entity : entitiesToKill) {
        _registry.kill_entity(entity);
    }
    
    // Détruire tous les projectiles
    view<game::ProjectileTag> projectileView(_registry);
    entitiesToKill.clear();
    for (auto entity : projectileView) {
        entitiesToKill.push_back(entity);
    }
    for (auto entity : entitiesToKill) {
        _registry.kill_entity(entity);
    }
    
    unloadPhysicsSystems();
}

void PlayingState::enter() {
    std::cout << "[PlayingState] Entering game..." << std::endl;
    
    // Charger les systèmes physiques
    loadPhysicsSystems();
    
    createBackground();
    createPlayer();
    _spawnTimer = 0.f;
    _score = 0;
    _gameOver = false;
    _nextState = GameState::PLAYING;
}

void PlayingState::exit() {
    std::cout << "[PlayingState] Exiting game..." << std::endl;
    cleanup();
}

void PlayingState::update(float deltaTime) {
    if (_gameOver) return;
    
    // 1. Input et logique du joueur
    updatePlayer(deltaTime);
    
    // 2. Spawn des ennemis
    _spawnTimer += deltaTime;
    if (_spawnTimer >= _spawnInterval) {
        spawnEnemy();
        _spawnTimer = 0.f;
    }
    
    // 3. PhysicsSystem s'occupe de TOUT le mouvement automatiquement
    if (_physicsSystem) {
        auto physics_update = (void(*)(void*, void*, float))dlsym(_physicsHandle, "physics_system_update");
        if (physics_update) {
            physics_update(_physicsSystem, &_registry, deltaTime);
        }
    }
    
    // 4. CollisionSystem détecte et gère les collisions automatiquement
    if (_collisionSystem) {
        auto collision_update = (void(*)(void*, void*))dlsym(_collisionHandle, "collision_system_update");
        if (collision_update) {
            collision_update(_collisionSystem, &_registry);
        }
    }
    
    // 5. Synchronise Position -> Transform pour le rendu
    syncTransforms();
    
    // 6. Vérifie game over et score
    checkGameOver();
    updateScore();
}

void PlayingState::render() {
    // Le RenderSystem s'en occupe
}

GameState PlayingState::getNextState() const {
    return _nextState;
}
