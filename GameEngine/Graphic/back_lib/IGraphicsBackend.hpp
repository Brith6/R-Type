#ifndef IGRAPHICSBACKEND_HPP_
#define IGRAPHICSBACKEND_HPP_

#include <string>
#include "../Components/hpp/Drawable.hpp"

namespace graphics {

    class IGraphicsBackend {
    public:
        virtual ~IGraphicsBackend() = default;
        
        virtual void init(unsigned int width, unsigned int height, const std::string& title) = 0;
        virtual bool isOpen() const = 0;
        virtual void pollEvents() = 0;
        virtual void clear(unsigned char r, unsigned char g, unsigned char b) = 0;
        virtual void display() = 0;
        virtual void shutdown() = 0;
        
        virtual void* loadTexture(const std::string& path) = 0;
        virtual void unloadTexture(void* texture) = 0;
        
        virtual void drawSprite(
            void* texture,
            float x, float y,
            float rotation,
            float scaleX, float scaleY,
            const component::Color& tint,
            const component::Rect* textureRect = nullptr
        ) = 0;
    };

}

#endif