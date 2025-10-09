/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Drawable Component
*/

#ifndef DRAWABLE_HPP_
#define DRAWABLE_HPP_

#include <string>
#include <vector>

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
    
    struct Animation {
        std::vector<Rect> frames;
        float frameDuration;
        bool loop;
    };
    
    struct Drawable {
        std::string texturePath;
        Color tint;
        bool visible;
        int layer;
        
        // Animation data
        bool isAnimated;
        Animation animation;
        size_t currentFrame;
        float frameTimer;
        
        // Texture rect
        bool hasTextureRect;
        Rect textureRect;
        
        // Origin for rotation/scale
        float originX;
        float originY;
        
        // Flip
        bool flipHorizontal;
        bool flipVertical;
    };
}

#endif /* !DRAWABLE_HPP_ */