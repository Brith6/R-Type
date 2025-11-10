#include "IGraphicsBackend.hpp"
#include "../Systems/InputEnums.hpp"
#include "IInputBackend.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <unordered_map>
#include <iostream>

namespace graphics {

class SFMLBackend : public IGraphicsBackend, public input::IInputBackend {
private:
    sf::RenderWindow* m_window;
    std::unordered_map<void*, sf::Texture*> m_textures;
    std::unordered_map<std::string, sf::Font*> m_fonts;
    std::unordered_map<sf::Keyboard::Key, bool> m_keyStates;  // Local key states for this window
    std::unordered_map<sf::Mouse::Button, bool> m_mouseButtonStates;  // Local mouse button states
    
    sf::Keyboard::Key mapToSFMLKey(int engineKey) const {
        switch(static_cast<input::Key>(engineKey)) {
            case input::Key::A: return sf::Keyboard::A;
            case input::Key::B: return sf::Keyboard::B;
            case input::Key::C: return sf::Keyboard::C;
            case input::Key::D: return sf::Keyboard::D;
            case input::Key::E: return sf::Keyboard::E;
            case input::Key::F: return sf::Keyboard::F;
            case input::Key::G: return sf::Keyboard::G;
            case input::Key::H: return sf::Keyboard::H;
            case input::Key::I: return sf::Keyboard::I;
            case input::Key::J: return sf::Keyboard::J;
            case input::Key::K: return sf::Keyboard::K;
            case input::Key::L: return sf::Keyboard::L;
            case input::Key::M: return sf::Keyboard::M;
            case input::Key::N: return sf::Keyboard::N;
            case input::Key::O: return sf::Keyboard::O;
            case input::Key::P: return sf::Keyboard::P;
            case input::Key::Q: return sf::Keyboard::Q;
            case input::Key::R: return sf::Keyboard::R;
            case input::Key::S: return sf::Keyboard::S;
            case input::Key::T: return sf::Keyboard::T;
            case input::Key::U: return sf::Keyboard::U;
            case input::Key::V: return sf::Keyboard::V;
            case input::Key::W: return sf::Keyboard::W;
            case input::Key::X: return sf::Keyboard::X;
            case input::Key::Y: return sf::Keyboard::Y;
            case input::Key::Z: return sf::Keyboard::Z;
            case input::Key::Space: return sf::Keyboard::Space;
            case input::Key::Enter: return sf::Keyboard::Enter;
            case input::Key::Escape: return sf::Keyboard::Escape;
            case input::Key::Up: return sf::Keyboard::Up;
            case input::Key::Down: return sf::Keyboard::Down;
            case input::Key::Left: return sf::Keyboard::Left;
            case input::Key::Right: return sf::Keyboard::Right;
            case input::Key::LControl: return sf::Keyboard::LControl;
            case input::Key::LShift: return sf::Keyboard::LShift;
            case input::Key::LAlt: return sf::Keyboard::LAlt;
            case input::Key::RControl: return sf::Keyboard::RControl;
            case input::Key::RShift: return sf::Keyboard::RShift;
            case input::Key::RAlt: return sf::Keyboard::RAlt;
            case input::Key::Tab: return sf::Keyboard::Tab;
            case input::Key::Backspace: return sf::Keyboard::Backspace;
            case input::Key::F1: return sf::Keyboard::F1;
            case input::Key::F2: return sf::Keyboard::F2;
            case input::Key::F3: return sf::Keyboard::F3;
            case input::Key::F4: return sf::Keyboard::F4;
            case input::Key::F5: return sf::Keyboard::F5;
            case input::Key::F6: return sf::Keyboard::F6;
            case input::Key::F7: return sf::Keyboard::F7;
            case input::Key::F8: return sf::Keyboard::F8;
            case input::Key::F9: return sf::Keyboard::F9;
            case input::Key::F10: return sf::Keyboard::F10;
            case input::Key::F11: return sf::Keyboard::F11;
            case input::Key::F12: return sf::Keyboard::F12;
            case input::Key::Num0: return sf::Keyboard::Num0;
            case input::Key::Num1: return sf::Keyboard::Num1;
            case input::Key::Num2: return sf::Keyboard::Num2;
            case input::Key::Num3: return sf::Keyboard::Num3;
            case input::Key::Num4: return sf::Keyboard::Num4;
            case input::Key::Num5: return sf::Keyboard::Num5;
            case input::Key::Num6: return sf::Keyboard::Num6;
            case input::Key::Num7: return sf::Keyboard::Num7;
            case input::Key::Num8: return sf::Keyboard::Num8;
            case input::Key::Num9: return sf::Keyboard::Num9;
            case input::Key::Numpad0: return sf::Keyboard::Numpad0;
            case input::Key::Numpad1: return sf::Keyboard::Numpad1;
            case input::Key::Numpad2: return sf::Keyboard::Numpad2;
            case input::Key::Numpad3: return sf::Keyboard::Numpad3;
            case input::Key::Numpad4: return sf::Keyboard::Numpad4;
            case input::Key::Numpad5: return sf::Keyboard::Numpad5;
            case input::Key::Numpad6: return sf::Keyboard::Numpad6;
            case input::Key::Numpad7: return sf::Keyboard::Numpad7;
            case input::Key::Numpad8: return sf::Keyboard::Numpad8;
            case input::Key::Numpad9: return sf::Keyboard::Numpad9;
            case input::Key::Add: return sf::Keyboard::Add;
            case input::Key::Subtract: return sf::Keyboard::Subtract;
            case input::Key::Multiply: return sf::Keyboard::Multiply;
            case input::Key::Divide: return sf::Keyboard::Divide;
            case input::Key::Unknown: return sf::Keyboard::Unknown;
            default: return sf::Keyboard::Unknown;
        }
    }

    sf::Mouse::Button mapToSFMLMouseButton(int engineButton) const {
        switch(static_cast<input::MouseButton>(engineButton)) {
            case input::MouseButton::Left: return sf::Mouse::Left;
            case input::MouseButton::Right: return sf::Mouse::Right;
            case input::MouseButton::Middle: return sf::Mouse::Middle;
            case input::MouseButton::XButton1: return sf::Mouse::XButton1;
            case input::MouseButton::XButton2: return sf::Mouse::XButton2;
            default: return sf::Mouse::ButtonCount;
        }
    }
    
public:
    SFMLBackend() : m_window(nullptr) {}
    
    ~SFMLBackend() override {
        shutdown();
    }
    
    // IInputBackend implementation
    bool isKeyPressed(int keyCode) const override {
        sf::Keyboard::Key sfmlKey = mapToSFMLKey(keyCode);
        auto it = m_keyStates.find(sfmlKey);
        if (it != m_keyStates.end()) {
            return it->second;
        }
        return false;
    }
    
    bool isMouseButtonPressed(int buttonCode) const override {
        sf::Mouse::Button sfmlButton = mapToSFMLMouseButton(buttonCode);
        auto it = m_mouseButtonStates.find(sfmlButton);
        if (it != m_mouseButtonStates.end()) {
            return it->second;
        }
        return false;
    }
    
    // Window management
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
            if (event.type == sf::Event::Closed) {
                m_window->close();
            }
            else if (event.type == sf::Event::KeyPressed) {
                m_keyStates[event.key.code] = true;
            }
            else if (event.type == sf::Event::KeyReleased) {
                m_keyStates[event.key.code] = false;
            }
            else if (event.type == sf::Event::MouseButtonPressed) {
                m_mouseButtonStates[event.mouseButton.button] = true;
            }
            else if (event.type == sf::Event::MouseButtonReleased) {
                m_mouseButtonStates[event.mouseButton.button] = false;
            }
            else if (event.type == sf::Event::LostFocus) {
                // Clear all key and mouse states when window loses focus
                m_keyStates.clear();
                m_mouseButtonStates.clear();
            }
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
        
        for (auto& pair : m_fonts) {
            delete pair.second;
        }
        m_fonts.clear();
    }
    
    // Texture management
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
    
    // Font management
    void* loadFont(const std::string& path, unsigned int fontSize) override {
        std::string key = path + "_" + std::to_string(fontSize);
        
        auto it = m_fonts.find(key);
        if (it != m_fonts.end()) {
            return it->second;
        }
        
        sf::Font* font = new sf::Font();
        if (!font->loadFromFile(path)) {
            std::cerr << "Failed to load font: " << path << std::endl;
            delete font;
            return nullptr;
        }
        
        m_fonts[key] = font;
        return font;
    }
    
    void unloadFont(void* font) override {
        for (auto it = m_fonts.begin(); it != m_fonts.end(); ++it) {
            if (it->second == font) {
                delete it->second;
                m_fonts.erase(it);
                return;
            }
        }
    }
    
    // Text drawing
    void drawText(
        void* font,
        const std::string& text,
        float x, float y,
        const component::Color& color,
        float rotation,
        float scaleX,
        float scaleY
    ) override {
        if (!m_window || !font) return;
        
        sf::Font* sfmlFont = static_cast<sf::Font*>(font);
        sf::Text sfmlText;
        
        sfmlText.setFont(*sfmlFont);
        sfmlText.setString(text);
        sfmlText.setFillColor(sf::Color(color.r, color.g, color.b, color.a));
        sfmlText.setPosition(x, y);
        sfmlText.setRotation(rotation);
        sfmlText.setScale(scaleX, scaleY);
        
        m_window->draw(sfmlText);
    }
    
    // Text measurements
    float getTextWidth(void* font, const std::string& text) override {
        if (!font) return 0.0f;
        
        sf::Font* sfmlFont = static_cast<sf::Font*>(font);
        sf::Text sfmlText;
        sfmlText.setFont(*sfmlFont);
        sfmlText.setString(text);
        
        return sfmlText.getLocalBounds().width;
    }
    
    float getTextHeight(void* font, const std::string& text) override {
        if (!font) return 0.0f;
        
        sf::Font* sfmlFont = static_cast<sf::Font*>(font);
        sf::Text sfmlText;
        sfmlText.setFont(*sfmlFont);
        sfmlText.setString(text);
        
        return sfmlText.getLocalBounds().height;
    }
    
    // Mouse position
    void getMousePosition(int& x, int& y) const override {
        if (!m_window) {
            x = 0;
            y = 0;
            return;
        }
        
        sf::Vector2i pos = sf::Mouse::getPosition(*m_window);
        x = pos.x;
        y = pos.y;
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
    
    input::IInputBackend* get_input_backend(graphics::IGraphicsBackend* graphicsBackend) {
        return dynamic_cast<input::IInputBackend*>(graphicsBackend);
    }
}