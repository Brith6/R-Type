/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Render System Implementation
*/

#include "../hpp/RenderSystem.hpp"
#include "../../Components/hpp/Drawable.hpp"
#include "../../Components/hpp/Transform.hpp"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>

void sys::RenderSystem::render(
    sf::RenderWindow &window,
    const std::vector<component::transform> &transforms,
    const std::vector<component::Drawable> &drawables
) {
    for (size_t i = 0; i < transforms.size() && i < drawables.size(); ++i) {
        const auto &t = transforms[i];
        const auto &d = drawables[i];

        if (!d.visible)
            continue;

        sf::Sprite sprite = d.createSprite();

        sprite.setPosition({t._x, t._y});

        sprite.setRotation(t._rotation);

        sprite.setScale({t._scale_x, t._scale_y});

        window.draw(sprite);
    }
}
