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
      _shootCooldown(0.3f), _score(0), _gameOver(false) {
    
    std::random_device rd;
    _rng.seed(rd());
}

void PlayingState::createPlayer() {
    std::cout << "[PlayingState] Creating player..." << std::endl;
    
    _playerEntity = _registry.spawn_entity();
    
    _registry.emplace_component<component::transform>(
        _playerEntity, 100.f, 300.f, 0.f, 2.f, 2.f
    );
    
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Ship/ship_1.png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.isAnimated = false;
    drawable.hasTextureRect = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    
    _registry.emplace_component<component::Drawable>(_playerEntity, drawable);
    
    _registry.emplace_component<PositionComponent>(_playerEntity, PositionComponent{100.f, 300.f});
    _registry.emplace_component<VelocityComponent>(_playerEntity, VelocityComponent{0.f, 0.f});
    _registry.emplace_component<ColliderComponent>(_playerEntity, ColliderComponent{32.f, 32.f});
    _registry.emplace_component<HealthComponent>(_playerEntity, HealthComponent{3});
    _registry.emplace_component<game::PlayerTag>(_playerEntity);
    
    BoundaryComponent bounds;
    bounds.minX = 0.f;
    bounds.maxX = 800.f;
    bounds.minY = 0.f;
    bounds.maxY = 600.f;
    bounds.behavior = BoundaryBehavior::STOP;
    _registry.emplace_component<BoundaryComponent>(_playerEntity, bounds);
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
    
    _registry.emplace_component<component::transform>(enemy, 800.f, yPos, 0.f, 2.f, 2.f);
    
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Enemy/enemy_" + std::to_string(enemyType) + ".png";
    drawable.tint = {255, 255, 255, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.isAnimated = false;
    drawable.hasTextureRect = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _registry.emplace_component<component::Drawable>(enemy, drawable);
    
    _registry.emplace_component<PositionComponent>(enemy, PositionComponent{800.f, yPos});
    _registry.emplace_component<VelocityComponent>(enemy, VelocityComponent{-100.f, 0.f});
    _registry.emplace_component<ColliderComponent>(enemy, ColliderComponent{30.f, 30.f});
    _registry.emplace_component<HealthComponent>(enemy, HealthComponent{1});
    _registry.emplace_component<DamageComponent>(enemy, DamageComponent{1});
    _registry.emplace_component<game::EnemyTag>(enemy);
    
    BoundaryComponent bounds;
    bounds.minX = -100.f;
    bounds.maxX = 900.f;
    bounds.minY = 0.f;
    bounds.maxY = 600.f;
    bounds.behavior = BoundaryBehavior::DIE;
    _registry.emplace_component<BoundaryComponent>(enemy, bounds);
}

void PlayingState::spawnProjectile() {
    auto* playerTransform = _registry.get_components<component::transform>().get_ptr(_playerEntity);
    if (!playerTransform) return;
    
    auto projectile = _registry.spawn_entity();
    
    float projX = playerTransform->_x + 34.f;
    float projY = playerTransform->_y + 20.f;
    
    _registry.emplace_component<component::transform>(projectile, projX, projY, 0.f, 1.f, 1.f);
    
    component::Drawable drawable;
    drawable.texturePath = "Assets/Textures/Bullet/bullet_1.png";
    drawable.tint = {255, 255, 100, 255};
    drawable.visible = true;
    drawable.layer = 2;
    drawable.isAnimated = false;
    drawable.hasTextureRect = false;
    drawable.originX = 0.f;
    drawable.originY = 0.f;
    drawable.flipHorizontal = false;
    drawable.flipVertical = false;
    _registry.emplace_component<component::Drawable>(projectile, drawable);
    
    _registry.emplace_component<PositionComponent>(projectile, PositionComponent{projX, projY});
    _registry.emplace_component<VelocityComponent>(projectile, VelocityComponent{400.f, 0.f});
    _registry.emplace_component<ColliderComponent>(projectile, ColliderComponent{10.f, 5.f});
    _registry.emplace_component<DamageComponent>(projectile, DamageComponent{1});
    _registry.emplace_component<game::ProjectileTag>(projectile);
    
    BoundaryComponent bounds;
    bounds.minX = -10.f;
    bounds.maxX = 810.f;
    bounds.minY = 0.f;
    bounds.maxY = 600.f;
    bounds.behavior = BoundaryBehavior::DIE;
    _registry.emplace_component<BoundaryComponent>(projectile, bounds);
}

void PlayingState::updatePlayer(float deltaTime) {
    auto* transform = _registry.get_components<component::transform>().get_ptr(_playerEntity);
    auto* position = _registry.get_components<PositionComponent>().get_ptr(_playerEntity);
    auto* velocity = _registry.get_components<VelocityComponent>().get_ptr(_playerEntity);
    
    if (!transform || !position || !velocity) return;
    
    input::InputManager& inputMgr = input::InputManager::getInstance();
    
    float speed = 300.f;
    velocity->vx = 0.f;
    velocity->vy = 0.f;
    
    if (inputMgr.isActionPressed("MoveUp")) velocity->vy = -speed;
    if (inputMgr.isActionPressed("MoveDown")) velocity->vy = speed;
    if (inputMgr.isActionPressed("MoveLeft")) velocity->vx = -speed;
    if (inputMgr.isActionPressed("MoveRight")) velocity->vx = speed;
    
    position->x += velocity->vx * deltaTime;
    position->y += velocity->vy * deltaTime;
    
    position->x = std::max(0.f, std::min(position->x, 766.f));
    position->y = std::max(0.f, std::min(position->y, 560.f));
    
    transform->_x = position->x;
    transform->_y = position->y;
    
    _shootTimer -= deltaTime;
    if (inputMgr.isActionPressed("Shoot") && _shootTimer <= 0.f) {
        spawnProjectile();
        _shootTimer = _shootCooldown;
    }
    
    if (inputMgr.isActionJustPressed("Pause")) {
        _nextState = GameState::MENU;
    }
}

void PlayingState::updateEnemies(float deltaTime) {
    view<PositionComponent, VelocityComponent, game::EnemyTag> enemyView(_registry);
    
    for (auto entity : enemyView) {
        auto* pos = _registry.get_components<PositionComponent>().get_ptr(entity);
        auto* vel = _registry.get_components<VelocityComponent>().get_ptr(entity);
        auto* transform = _registry.get_components<component::transform>().get_ptr(entity);
        
        if (pos && vel) {
            pos->x += vel->vx * deltaTime;
            pos->y += vel->vy * deltaTime;
            
            if (transform) {
                transform->_x = pos->x;
                transform->_y = pos->y;
            }
            
            if (pos->x < -50.f) {
                _registry.kill_entity(entity);
            }
        }
    }
}

void PlayingState::updateProjectiles(float deltaTime) {
    view<PositionComponent, VelocityComponent, game::ProjectileTag> projView(_registry);
    
    for (auto entity : projView) {
        auto* pos = _registry.get_components<PositionComponent>().get_ptr(entity);
        auto* vel = _registry.get_components<VelocityComponent>().get_ptr(entity);
        auto* transform = _registry.get_components<component::transform>().get_ptr(entity);
        
        if (pos && vel) {
            pos->x += vel->vx * deltaTime;
            pos->y += vel->vy * deltaTime;
            
            if (transform) {
                transform->_x = pos->x;
                transform->_y = pos->y;
            }
            
            if (pos->x > 810.f || pos->x < -10.f) {
                _registry.kill_entity(entity);
            }
        }
    }
}

void PlayingState::updateCollisions() {
    auto& positions = _registry.get_components<PositionComponent>();
    auto& colliders = _registry.get_components<ColliderComponent>();
    auto& healths = _registry.get_components<HealthComponent>();
    auto& damages = _registry.get_components<DamageComponent>();
    view<PositionComponent, ColliderComponent, DamageComponent> damagerView(_registry);
    view<PositionComponent, ColliderComponent, HealthComponent> targetView(_registry);
    
    for (auto damagerEntity : damagerView) {
        auto* damagerPos = positions.get_ptr(damagerEntity);
        auto* damagerCol = colliders.get_ptr(damagerEntity);
        auto* damage = damages.get_ptr(damagerEntity);
        
        if (!damagerPos || !damagerCol || !damage) continue;
        
        for (auto targetEntity : targetView) {
            if (damagerEntity == targetEntity) continue;
            
            auto* targetPos = positions.get_ptr(targetEntity);
            auto* targetCol = colliders.get_ptr(targetEntity);
            auto* health = healths.get_ptr(targetEntity);
            
            if (!targetPos || !targetCol || !health) continue;
            
            bool collision = (damagerPos->x < targetPos->x + targetCol->width &&
                            damagerPos->x + damagerCol->width > targetPos->x &&
                            damagerPos->y < targetPos->y + targetCol->height &&
                            damagerPos->y + damagerCol->height > targetPos->y);
            
            if (collision) {
                health->hp -= damage->amount;
                _registry.kill_entity(damagerEntity);
                
                if (health->hp <= 0) {
                    if (_registry.get_components<game::EnemyTag>().has(targetEntity)) {
                        _score += 100;
                        std::cout << "[PlayingState] Enemy destroyed! Score: " << _score << std::endl;
                    }
                    if (targetEntity == _playerEntity) {
                        _gameOver = true;
                        std::cout << "[PlayingState] Player destroyed!" << std::endl;
                    }
                    _registry.kill_entity(targetEntity);
                }
                break;
            }
        }
    }
}

void PlayingState::updateAnimations(float deltaTime) {
    auto& drawables = _registry.get_components<component::Drawable>();
    for (size_t i = 0; i < drawables.size(); ++i) {
        auto* d = drawables.get_ptr(i);
        if (!d || !d->isAnimated) continue;
        
        d->frameTimer += deltaTime;
        if (d->frameTimer >= d->animation.frameDuration) {
            d->frameTimer = 0.f;
            d->currentFrame++;
            if (d->currentFrame >= d->animation.frames.size()) {
                d->currentFrame = d->animation.loop ? 0 : d->animation.frames.size() - 1;
            }
            d->textureRect = d->animation.frames[d->currentFrame];
        }
    }
}

void PlayingState::checkGameOver() {
    if (_gameOver) {
        std::cout << "[PlayingState] GAME OVER! Final Score: " << _score << std::endl;
        _nextState = GameState::MENU;
    }
}

void PlayingState::cleanup() {
    std::cout << "[PlayingState] Cleaning up..." << std::endl;
}

void PlayingState::enter() {
    std::cout << "[PlayingState] Entering game..." << std::endl;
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
    updatePlayer(deltaTime);
    updateEnemies(deltaTime);
    updateProjectiles(deltaTime);
    updateCollisions();
    updateAnimations(deltaTime);
    checkGameOver();
    
    _spawnTimer += deltaTime;
    if (_spawnTimer >= _spawnInterval) {
        spawnEnemy();
        _spawnTimer = 0.f;
    }
}

void PlayingState::render() {
}

GameState PlayingState::getNextState() const {
    return _nextState;
}
