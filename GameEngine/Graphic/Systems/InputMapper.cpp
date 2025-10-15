/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Input Mapper Implementation
*/

#include "InputMapper.hpp"

namespace input {
    
    int toBackendKey(input::Key key) {
        return static_cast<int>(key);
    }
    
    int toBackendMouseButton(input::MouseButton button) {
        return static_cast<int>(button);
    }
    
}