/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Drawable Component
*/

#ifndef DRAWABLE_HPP_
#define DRAWABLE_HPP_

#include <string>

namespace component {
    struct Color {
        unsigned char r;
        unsigned char g;
        unsigned char b;
        unsigned char a;
    };
    
    struct Rect {
        int x;
        int y;
        int width;
        int height;
    };
    
    struct Drawable {
        std::string texturePath;
        Color tint;
        bool visible;
        int layer;
        bool hasTextureRect;
        Rect textureRect;
    };
}

#endif /* !DRAWABLE_HPP_ */