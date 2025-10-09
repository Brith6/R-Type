/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Text Component
*/

#ifndef TEXT_HPP_
#define TEXT_HPP_

#include <string>
#include "Drawable.hpp"

namespace component {
    
    enum class TextAlignment {
        LEFT,
        CENTER,
        RIGHT
    };
    
    struct Text {
        std::string content;
        std::string fontPath;
        unsigned int fontSize;
        Color color;
        
        // Position and layer
        float x;
        float y;
        int layer;
        
        // Style
        bool bold;
        bool italic;
        bool underlined;
        
        // Alignment
        TextAlignment alignment;
        
        // Visibility
        bool visible;
        
        // Outline/Shadow
        bool hasOutline;
        Color outlineColor;
        float outlineThickness;
        
        bool hasShadow;
        Color shadowColor;
        float shadowOffsetX;
        float shadowOffsetY;
    };
}

#endif /* !TEXT_HPP_ */
