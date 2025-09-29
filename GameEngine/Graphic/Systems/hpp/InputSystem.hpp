#pragma once
#include <SFML/Window.hpp>
#include <unordered_map>
#include <string>

using Entity = int;

enum class Action {
    MoveUp,
    MoveDown,
    MoveLeft,
    MoveRight,
    Fire,
    Jump,
};

namespace sys {
class InputSystem {
public:
    InputSystem();

    void update();

    bool isActionPressed(Entity entity, Action action) const;

    void bindKey(Entity entity, Action action, sf::Keyboard::Key key);

private:
    std::unordered_map<Entity, std::unordered_map<Action, sf::Keyboard::Key>> keyBindings;

    std::unordered_map<Entity, std::unordered_map<Action, bool>> actionStates;
};
}
