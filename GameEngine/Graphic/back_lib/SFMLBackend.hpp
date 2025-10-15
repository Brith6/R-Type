#ifndef SFMLBACKEND_HPP_
#define SFMLBACKEND_HPP_

#include "IGraphicsBackend.hpp"
#include <unordered_map>

namespace sf {
    class RenderWindow;
    class Texture;
}

namespace graphics {

    class SFMLBackend : public IGraphicsBackend {
    public:
        SFMLBackend();
        ~SFMLBackend() override;
        
        void init(unsigned int width, unsigned int height, const std::string& title) override;
        bool isOpen() const override;
        void pollEvents() override;
        void clear(unsigned char r, unsigned char g, unsigned char b) override;
        void display() override;
        void shutdown() override;
        
        void* loadTexture(const std::string& path) override;
        void unloadTexture(void* texture) override;
        
        void drawSprite(
            void* texture,
            float x, float y,
            float rotation,
            float scaleX, float scaleY,
            const component::Color& tint,
            const component::Rect* textureRect
        ) override;
        
    private:
        sf::RenderWindow* m_window;
        std::unordered_map<void*, sf::Texture*> m_textures;
    };

}

#endif