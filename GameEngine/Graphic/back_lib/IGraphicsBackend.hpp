#ifndef IGRAPHICSBACKEND_HPP_
#define IGRAPHICSBACKEND_HPP_

#include <string>
#include "../Components/hpp/Drawable.hpp"

namespace graphics {

    class IGraphicsBackend {
    public:
        virtual ~IGraphicsBackend() = default;
        
        // Window management
        virtual void init(unsigned int width, unsigned int height, const std::string& title) = 0;
        virtual bool isOpen() const = 0;
        virtual void pollEvents() = 0;
        virtual void clear(unsigned char r, unsigned char g, unsigned char b) = 0;
        virtual void display() = 0;
        virtual void shutdown() = 0;
        
        // Texture management
        virtual void* loadTexture(const std::string& path) = 0;
        virtual void unloadTexture(void* texture) = 0;
        
        // Sprite drawing
        virtual void drawSprite(
            void* texture,
            float x, float y,
            float rotation,
            float scaleX, float scaleY,
            const component::Color& tint,
            const component::Rect* textureRect = nullptr
        ) = 0;
        
        // Font management
        virtual void* loadFont(const std::string& path, unsigned int fontSize) = 0;
        virtual void unloadFont(void* font) = 0;
        
        // Text drawing
        virtual void drawText(
            void* font,
            const std::string& text,
            float x, float y,
            const component::Color& color,
            float rotation = 0.0f,
            float scaleX = 1.0f,
            float scaleY = 1.0f
        ) = 0;
        
        // Text measurements (useful for UI layout)
        virtual float getTextWidth(void* font, const std::string& text) = 0;
        virtual float getTextHeight(void* font, const std::string& text) = 0;
        
        // Mouse position (for UI interactions)
        virtual void getMousePosition(int& x, int& y) const = 0;
    };

}

#endif