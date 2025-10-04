/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Input Mapper
*/

#ifndef INPUTMAPPER_HPP_
#define INPUTMAPPER_HPP_

#include "InputEnums.hpp"

namespace input {
    int toBackendKey(input::Key key);
    int toBackendMouseButton(input::MouseButton button);
}

#endif