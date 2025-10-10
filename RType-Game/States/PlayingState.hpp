#ifndef PLAYINGSTATE_HPP_
#define PLAYINGSTATE_HPP_

#include "GameStateManager.hpp"
#include "../../GameEngine/Registry/Registry.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include <random>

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
    
    void createPlayer();
    void createBackground();
    void spawnEnemy();
    void spawnProjectile();
    void updatePlayer(float deltaTime);
    void updateEnemies(float deltaTime);
    void updateProjectiles(float deltaTime);
    void updateCollisions();
    void updateAnimations(float deltaTime);
    void checkGameOver();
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
