/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** RTypeGame
*/

#include "RTypeGame.hpp"
#include "../States/MenuState.hpp"
#include "../States/PlayingState.hpp"
#include "LoginPacket.hpp"
#include "InputPacket.hpp"
#include "GameStatePacket.hpp"
#include <iostream>
#include <chrono>

RTypeGame::RTypeGame(graphics::IGraphicsBackend* backend)
    : _backend(backend), _isRunning(false), _shouldStop(false) {
}

RTypeGame::~RTypeGame() {
    stop();
}

void RTypeGame::start() {
    std::cout << "[RTypeGame] Starting..." << std::endl;
    
    if (_isRunning) {
        return;
    }
    
    _stateManager.pushState(std::make_unique<MenuState>(_registry, _backend));
    
    _isRunning = true;
    _shouldStop = false;
}

void RTypeGame::stop() {
    std::cout << "[RTypeGame] Stopping..." << std::endl;
    
    _shouldStop = true;
    _isRunning = false;
}

void RTypeGame::update(float deltaTime) {
    if (!_isRunning || _shouldStop) {
        return;
    }
    
    processIncomingPackets();
    _stateManager.update(deltaTime);
    generateGameStatePacket();
}

void RTypeGame::render() {
    if (!_isRunning || _shouldStop || !_backend) {
        return;
    }
    
    _backend->clear(0, 0, 0);
    _stateManager.render();
    _backend->display();
}

void RTypeGame::processIncomingPackets() {
    std::lock_guard<std::mutex> lock(_incomingMutex);
    
    while (!_incomingPackets.empty()) {
        auto packet = _incomingPackets.front();
        _incomingPackets.pop();
        
        switch (packet->getType()) {
            case PacketType::LOGIN: {
                auto* login = dynamic_cast<LoginPacket*>(packet.get());
                break;
            }
            
            case PacketType::INPUT: {
                auto* input = dynamic_cast<InputPacket*>(packet.get());
                break;
            }
            
            case PacketType::PING: {
                std::cout << "[RTypeGame] Received PING" << std::endl;
                break;
            }
            
            default:
                break;
        }
    }
}

void RTypeGame::generateGameStatePacket() {
    if (_stateManager.getCurrentState() != GameState::PLAYING) {
        return;
    }
    
    auto statePkt = std::make_shared<GameStatePacket>();
    statePkt->frame = 0;
    statePkt->score = 0;
    statePkt->gameOver = false;
    
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    _outgoingPackets.push(statePkt);
}

std::vector<IPacket*> RTypeGame::getData() {
    std::lock_guard<std::mutex> lock(_outgoingMutex);
    std::vector<IPacket*> result;
    
    while (!_outgoingPackets.empty()) {
        auto packet = _outgoingPackets.front();
        _outgoingPackets.pop();
        
        IPacket* copy = nullptr;
        
        switch (packet->getType()) {
            case PacketType::GAME_STATE:
                copy = new GameStatePacket(*dynamic_cast<GameStatePacket*>(packet.get()));
                break;
            default:
                break;
        }
        
        if (copy) {
            result.push_back(copy);
        }
    }
    
    return result;
}

void RTypeGame::setData(std::vector<IPacket*> listData) {
    std::lock_guard<std::mutex> lock(_incomingMutex);
    
    for (auto* packet : listData) {
        if (!packet) continue;
        
        std::shared_ptr<IPacket> sharedPacket;
        
        switch (packet->getType()) {
            case PacketType::LOGIN: {
                auto* login = dynamic_cast<LoginPacket*>(packet);
                if (login) {
                    sharedPacket = std::make_shared<LoginPacket>(*login);
                }
                break;
            }
            
            case PacketType::INPUT: {
                auto* input = dynamic_cast<InputPacket*>(packet);
                if (input) {
                    sharedPacket = std::make_shared<InputPacket>(*input);
                }
                break;
            }
            
            case PacketType::GAME_STATE: {
                auto* state = dynamic_cast<GameStatePacket*>(packet);
                if (state) {
                    sharedPacket = std::make_shared<GameStatePacket>(*state);
                }
                break;
            }
            
            default:
                continue;
        }
        
        if (sharedPacket) {
            _incomingPackets.push(sharedPacket);
        }
    }
}
