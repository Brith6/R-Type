/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** UI Element Component
*/

#ifndef UIELEMENT_HPP_
#define UIELEMENT_HPP_

#include <string>
#include "Drawable.hpp"

namespace component {
    
    enum class UIElementType {
        BUTTON,
        PANEL,
        SLIDER,
        CHECKBOX,
        TEXTBOX,
        IMAGE,
        CONTAINER
    };
    
    enum class UIState {
        NORMAL,
        HOVERED,
        PRESSED,
        DISABLED
    };
    
    struct UIElement {
        UIElementType type;
        UIState state;
        
        // Position and dimensions
        float x;
        float y;
        float width;
        float height;
        
        // Anchoring (for responsive UI)
        bool anchorLeft;
        bool anchorRight;
        bool anchorTop;
        bool anchorBottom;
        
        // Visibility and interactivity
        bool visible;
        bool interactive;
        bool enabled;
        
        // Layer/depth
        int layer;
        
        // Parent-child relationship (entity ID)
        size_t parentEntity;
        bool hasParent;
        
        // Style
        Color backgroundColor;
        Color borderColor;
        float borderThickness;
        
        // Hover/Click detection state
        bool isHovered;
        bool isPressed;
        bool wasClicked;
    };
    
    // Specific UI components
    struct Button {
        std::string label;
        std::string actionName;  // Action to trigger when clicked
    };
    
    struct Slider {
        float minValue;
        float maxValue;
        float currentValue;
        bool isVertical;
    };
    
    struct Checkbox {
        bool isChecked;
        std::string label;
    };
    
    struct TextBox {
        std::string content;
        std::string placeholder;
        size_t maxLength;
        bool isFocused;
        size_t cursorPosition;
        bool isPassword;
    };
}

#endif /* !UIELEMENT_HPP_ */
