#include "GameStateManager.hpp"
#include <iostream>

GameStateManager::GameStateManager() 
    : _currentState(GameState::MENU), _running(true) {}

void GameStateManager::pushState(std::unique_ptr<IState> state) {
    if (!_states.empty()) {
        _states.top()->exit();
    }
    _states.push(std::move(state));
    _states.top()->enter();
}

void GameStateManager::popState() {
    if (!_states.empty()) {
        _states.top()->exit();
        _states.pop();
        if (!_states.empty()) {
            _states.top()->enter();
        }
    }
}

void GameStateManager::changeState(std::unique_ptr<IState> state) {
    if (!_states.empty()) {
        _states.top()->exit();
        _states.pop();
    }
    _states.push(std::move(state));
    _states.top()->enter();
}

void GameStateManager::update(float deltaTime) {
    if (!_states.empty()) {
        _states.top()->update(deltaTime);
        
        GameState nextState = _states.top()->getNextState();
        
        // Gérer les transitions d'état
        if (nextState != _currentState) {
            std::cout << "[StateManager] Transition: " << (int)_currentState 
                      << " -> " << (int)nextState << std::endl;
            
            if (nextState == GameState::QUIT) {
                std::cout << "[StateManager] Quitting game..." << std::endl;
                _running = false;
            }
            
            _currentState = nextState;
        }
    }
}

void GameStateManager::render() {
    if (!_states.empty()) {
        _states.top()->render();
    }
}

bool GameStateManager::isRunning() const { 
    return _running && !_states.empty(); 
}

GameState GameStateManager::getCurrentState() const { 
    return _currentState; 
}

void GameStateManager::setCurrentState(GameState state) { 
    _currentState = state; 
}
