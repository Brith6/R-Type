#include "InputManager.hpp"
#include "InputMapper.hpp"
#include <algorithm>
#include <iostream>

namespace input {

InputManager& InputManager::getInstance() {
    static InputManager instance;
    return instance;
}

InputManager::InputManager() : _backend(nullptr) {
}

void InputManager::setBackend(IInputBackend* backend) {
    _backend = backend;
}

void InputManager::createAction(const std::string& actionName) {
    if (_actions.find(actionName) == _actions.end()) {
        _actions[actionName] = ActionBinding();
    }
}

void InputManager::bindKey(const std::string& actionName, Key key) {
    createAction(actionName);
    auto& binding = _actions[actionName];
    if (std::find(binding.keys.begin(), binding.keys.end(), key) == binding.keys.end()) {
        binding.keys.push_back(key);
    }
}

void InputManager::bindMouseButton(const std::string& actionName, MouseButton button) {
    createAction(actionName);
    auto& binding = _actions[actionName];
    if (std::find(binding.mouseButtons.begin(), binding.mouseButtons.end(), button) == binding.mouseButtons.end()) {
        binding.mouseButtons.push_back(button);
    }
}

void InputManager::unbindKey(const std::string& actionName, Key key) {
    auto it = _actions.find(actionName);
    if (it != _actions.end()) {
        auto& keys = it->second.keys;
        keys.erase(std::remove(keys.begin(), keys.end(), key), keys.end());
    }
}

bool InputManager::isActionPressed(const std::string& actionName) const {
    auto it = _actions.find(actionName);
    if (it == _actions.end()) return false;
    
    for (const auto& key : it->second.keys) {
        if (isKeyPressed(key)) return true;
    }
    
    for (const auto& button : it->second.mouseButtons) {
        if (isMouseButtonPressed(button)) return true;
    }
    
    return false;
}

bool InputManager::isActionJustPressed(const std::string& actionName) const {
    auto it = _actions.find(actionName);
    if (it == _actions.end()) return false;
    
    for (const auto& key : it->second.keys) {
        if (isKeyJustPressed(key)) return true;
    }
    
    return false;
}

bool InputManager::isActionJustReleased(const std::string& actionName) const {
    auto it = _actions.find(actionName);
    if (it == _actions.end()) return false;
    
    for (const auto& key : it->second.keys) {
        if (isKeyJustReleased(key)) return true;
    }
    
    return false;
}

bool InputManager::isKeyPressed(Key key) const {
    if (!_backend) return false;
    int keyCode = toBackendKey(key);
    return _backend->isKeyPressed(keyCode);
}

bool InputManager::isKeyJustPressed(Key key) const {
    auto currentIt = _keyStates.find(key);
    auto previousIt = _previousKeyStates.find(key);
    
    bool currentState = (currentIt != _keyStates.end() && currentIt->second);
    bool previousState = (previousIt != _previousKeyStates.end() && previousIt->second);
    
    return currentState && !previousState;
}

bool InputManager::isKeyJustReleased(Key key) const {
    auto currentIt = _keyStates.find(key);
    auto previousIt = _previousKeyStates.find(key);
    
    bool currentState = (currentIt != _keyStates.end() && currentIt->second);
    bool previousState = (previousIt != _previousKeyStates.end() && previousIt->second);
    
    return !currentState && previousState;
}

bool InputManager::isMouseButtonPressed(MouseButton button) const {
    if (!_backend) return false;
    int buttonCode = toBackendMouseButton(button);
    return _backend->isMouseButtonPressed(buttonCode);
}

float InputManager::getAxis(const std::string& axisName) const {
    auto it = _axes.find(axisName);
    if (it == _axes.end()) return 0.0f;
    
    bool negative = isKeyPressed(it->second.negativeKey);
    bool positive = isKeyPressed(it->second.positiveKey);
    
    if (negative && !positive) return -1.0f;
    if (positive && !negative) return 1.0f;
    return 0.0f;
}

void InputManager::createAxis(const std::string& axisName, Key negative, Key positive) {
    _axes[axisName] = {negative, positive};
}

void InputManager::update() {
    _previousKeyStates = _keyStates;
    
    for (int i = 0; i < static_cast<int>(Key::Unknown); ++i) {
        Key key = static_cast<Key>(i);
        _keyStates[key] = isKeyPressed(key);
    }
}

}