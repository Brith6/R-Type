/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Drawable Component Implementation
*/

#include "../hpp/Drawable.hpp"
#include <unordered_map>
#include <unordered_map>

sf::Sprite component::Drawable::createSprite() const 
{
    static std::unordered_map<std::string, sf::Texture> cache;
    static sf::Texture defaultTexture;

    if (defaultTexture.getSize().x == 0) {
        sf::Image img;
        img.create(50, 50, sf::Color::White);  // crée l'image blanche
        defaultTexture.create(50, 50);
        defaultTexture.update(img);             // applique l'image à la texture
    }

    sf::Sprite sprite(defaultTexture);

    if (!texturePath.empty()) {
        auto it = cache.find(texturePath);
        if (it == cache.end()) {
            sf::Texture tex;
            if (!tex.loadFromFile(texturePath))
                return sprite;
            it = cache.emplace(texturePath, std::move(tex)).first;
        }
        sprite.setTexture(it->second);
    }

    if (color.has_value())
        sprite.setColor(color.value());

    return sprite;
}
