/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Drawable Component
*/

#ifndef DRAWABLE_HPP_
#define DRAWABLE_HPP_

#include <SFML/Graphics.hpp>
#include <string>
#include <optional>

namespace component {
    struct Drawable {
        std::string texturePath;
        std::optional<sf::Color> color;
        bool visible;
        int layer;

        sf::Sprite createSprite() const;
    };
}

#endif /* !DRAWABLE_HPP_ */
