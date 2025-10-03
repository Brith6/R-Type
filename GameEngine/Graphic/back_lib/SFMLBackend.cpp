#include "IGraphicsBackend.hpp"
#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <iostream>

namespace graphics {

class SFMLBackend : public IGraphicsBackend {
private:
    sf::RenderWindow* m_window;
    std::unordered_map<void*, sf::Texture*> m_textures;
    
public:
    SFMLBackend() : m_window(nullptr) {}
    
    ~SFMLBackend() override {
        shutdown();
    }
    
    void init(unsigned int width, unsigned int height, const std::string& title) override {
        if (!m_window) {
            m_window = new sf::RenderWindow(sf::VideoMode(width, height), title);
            m_window->setFramerateLimit(60);
        }
    }
    
    bool isOpen() const override {
        return m_window && m_window->isOpen();
    }
    
    void pollEvents() override {
        if (!m_window) return;
        
        sf::Event event;
        while (m_window->pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                m_window->close();
        }
    }
    
    void clear(unsigned char r, unsigned char g, unsigned char b) override {
        if (m_window)
            m_window->clear(sf::Color(r, g, b));
    }
    
    void display() override {
        if (m_window)
            m_window->display();
    }
    
    void shutdown() override {
        if (m_window) {
            m_window->close();
            delete m_window;
            m_window = nullptr;
        }
        
        for (auto& pair : m_textures) {
            delete pair.second;
        }
        m_textures.clear();
    }
    
    void* loadTexture(const std::string& path) override {
        sf::Texture* tex = new sf::Texture();
        if (!tex->loadFromFile(path)) {
            std::cerr << "Failed to load texture: " << path << std::endl;
            delete tex;
            return nullptr;
        }
        
        m_textures[tex] = tex;
        return tex;
    }
    
    void unloadTexture(void* texture) override {
        auto it = m_textures.find(texture);
        if (it != m_textures.end()) {
            delete it->second;
            m_textures.erase(it);
        }
    }
    
    void drawSprite(
        void* texture,
        float x, float y,
        float rotation,
        float scaleX, float scaleY,
        const component::Color& tint,
        const component::Rect* textureRect
    ) override {
        if (!m_window || !texture) return;
        
        sf::Texture* tex = static_cast<sf::Texture*>(texture);
        sf::Sprite sprite(*tex);
        
        sprite.setPosition(x, y);
        sprite.setRotation(rotation);
        sprite.setScale(scaleX, scaleY);
        sprite.setColor(sf::Color(tint.r, tint.g, tint.b, tint.a));
        
        if (textureRect) {
            sprite.setTextureRect(sf::IntRect(
                textureRect->x, textureRect->y,
                textureRect->width, textureRect->height
            ));
        }
        
        m_window->draw(sprite);
    }
};

}

extern "C" {
    graphics::IGraphicsBackend* create_backend() {
        return new graphics::SFMLBackend();
    }
    
    void destroy_backend(graphics::IGraphicsBackend* backend) {
        delete backend;
    }
}
