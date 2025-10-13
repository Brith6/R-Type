#ifndef PLAYINGSTATE_HPP_
#define PLAYINGSTATE_HPP_

#include "GameStateManager.hpp"
#include "../../GameEngine/Registry/Registry.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include <random>
#include <dlfcn.h>

class PlayingState : public IState {
private:
    registry& _registry;
    graphics::IGraphicsBackend* _backend;
    GameState _nextState;
    
    registry::entity_t _playerEntity;
    registry::entity_t _backgroundEntity;
    
    float _spawnTimer;
    float _spawnInterval;
    float _shootTimer;
    float _shootCooldown;
    int _score;
    bool _gameOver;
    
    std::mt19937 _rng;
    
    // Systèmes physiques chargés dynamiquement
    void* _physicsSystem;
    void* _collisionSystem;
    void* _physicsHandle;
    void* _collisionHandle;
    
    // Gestion des systèmes
    void loadPhysicsSystems();
    void unloadPhysicsSystems();
    
    // Création d'entités
    void createPlayer();
    void createBackground();
    void spawnEnemy();
    void spawnProjectile();
    
    // Update logique
    void updatePlayer(float deltaTime);
    void syncTransforms();  // Synchronise Position -> Transform
    void checkGameOver();
    void updateScore();
    void cleanup();

public:
    PlayingState(registry& reg, graphics::IGraphicsBackend* backend);
    void enter() override;
    void exit() override;
    void update(float deltaTime) override;
    void render() override;
    GameState getNextState() const override;
};
#endif