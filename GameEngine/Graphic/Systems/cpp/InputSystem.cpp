#include "InputSystem.hpp"

namespace sys {

InputSystem::InputSystem() {}

void InputSystem::bindKey(Entity entity, Action action, sf::Keyboard::Key key) {
    keyBindings[entity][action] = key;
    actionStates[entity][action] = false;
}

void InputSystem::update() {
    for (auto &entityPair : keyBindings) {
        Entity entity = entityPair.first;
        for (auto &actionPair : entityPair.second) {
            Action action = actionPair.first;
            sf::Keyboard::Key key = actionPair.second;

            actionStates[entity][action] = sf::Keyboard::isKeyPressed(key);
        }
    }
}

bool InputSystem::isActionPressed(Entity entity, Action action) const {
    auto itEntity = actionStates.find(entity);
    if (itEntity == actionStates.end())
        return false;

    auto itAction = itEntity->second.find(action);
    if (itAction == itEntity->second.end())
        return false;

    return itAction->second;
}

}
