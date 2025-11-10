/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** main_game_client - Full game client with SFML rendering and metrics overlay
*/

#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>
#include <boost/asio.hpp>
#include "ClientRoom.hpp"
#include "../../RType-Game/UI/MetricsOverlay.hpp"

// Minimal SFML Backend for metrics rendering
class MinimalSFMLBackend : public graphics::IGraphicsBackend {
private:
    sf::RenderWindow& _window;
    std::map<std::string, sf::Font*> _fonts;
    
public:
    MinimalSFMLBackend(sf::RenderWindow& window) : _window(window) {}
    
    ~MinimalSFMLBackend() {
        for (auto& [path, font] : _fonts) {
            delete font;
        }
    }
    
    void init(unsigned int width, unsigned int height, const std::string& title) override {}
    bool isOpen() const override { return _window.isOpen(); }
    void pollEvents() override {}
    
    void clear(unsigned char r, unsigned char g, unsigned char b) override {
        _window.clear(sf::Color(r, g, b));
    }
    
    void display() override {
        _window.display();
    }
    
    void shutdown() override {
        _window.close();
    }
    
    void* loadFont(const std::string& path, unsigned int size) override {
        if (_fonts.find(path) != _fonts.end()) {
            return _fonts[path];
        }
        
        auto font = new sf::Font();
        if (font->loadFromFile(path)) {
            _fonts[path] = font;
            return font;
        }
        delete font;
        return nullptr;
    }
    
    void unloadFont(void* font) override {
        // Fonts are managed by the map
    }
    
    void drawText(void* font, const std::string& text, float x, float y,
                  const component::Color& color, float rotation,
                  float scaleX, float scaleY) override {
        if (!font) return;
        
        sf::Text sfText;
        sfText.setFont(*static_cast<sf::Font*>(font));
        sfText.setString(text);
        sfText.setCharacterSize(16);
        sfText.setFillColor(sf::Color(color.r, color.g, color.b, color.a));
        sfText.setPosition(x, y);
        sfText.setRotation(rotation);
        sfText.setScale(scaleX, scaleY);
        
        _window.draw(sfText);
    }
    
    // Stub implementations for unused methods
    void* loadTexture(const std::string& path) override { return nullptr; }
    void unloadTexture(void* texture) override {}
    void drawSprite(void* texture, float x, float y, float rotation,
                   float scaleX, float scaleY, const component::Color& tint,
                   const component::Rect* rect) override {}
    float getTextWidth(void* font, const std::string& text) override { return 0; }
    float getTextHeight(void* font, const std::string& text) override { return 0; }
    void getMousePosition(int& x, int& y) const override { x = 0; y = 0; }
};

int main(int ac, char** av) {
    if (ac != 3) {
        std::cerr << "Usage: ./r-type_game_client <server_ip> <game_port>" << std::endl;
        return 84;
    }

    try {
        // Create SFML window
        sf::RenderWindow window(sf::VideoMode(1200, 800), "R-Type Game Client");
        window.setFramerateLimit(60);
        
        // Create backend for metrics
        MinimalSFMLBackend backend(window);
        
        // Create metrics overlay
        auto metrics = std::make_unique<game::MetricsOverlay>(&backend);
        metrics->show(); // Start visible
        
        // Setup networking
        boost::asio::io_context io_context;
        auto guard = boost::asio::make_work_guard(io_context);
        
        std::string host = av[1];
        uint16_t port = static_cast<uint16_t>(std::atoi(av[2]));
        
        ClientRoom client_room(io_context, host, port);
        
        // Start network thread
        std::thread net_thread([&io_context]() {
            std::cout << "[GAME CLIENT] Network thread started" << std::endl;
            io_context.run();
            std::cout << "[GAME CLIENT] Network thread ended" << std::endl;
        });
        
        std::cout << "[GAME CLIENT] Connected to " << host << ":" << port << std::endl;
        std::cout << "[GAME CLIENT] Press M to toggle metrics" << std::endl;
        std::cout << "[GAME CLIENT] Press ESC to quit" << std::endl;
        
        // Game loop
        sf::Clock clock;
        sf::Clock fps_clock;
        int frame_count = 0;
        float fps = 0.0f;
        
        bool m_was_pressed = false;
        
        while (window.isOpen()) {
            // Handle events
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                }
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        window.close();
                    }
                }
            }
            
            // Toggle metrics with M key
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::M)) {
                if (!m_was_pressed) {
                    metrics->toggle();
                    std::cout << "[GAME CLIENT] Metrics overlay toggled" << std::endl;
                    m_was_pressed = true;
                }
            } else {
                m_was_pressed = false;
            }
            
            // Calculate delta time
            float deltaTime = clock.restart().asSeconds();
            
            // Update FPS counter
            frame_count++;
            if (fps_clock.getElapsedTime().asSeconds() >= 1.0f) {
                fps = frame_count / fps_clock.restart().asSeconds();
                frame_count = 0;
            }
            
            // Update metrics
            metrics->updateFPS(deltaTime);
            
            // TODO: Get real network metrics from ClientRoom
            game::NetworkMetrics net_metrics;
            net_metrics.rtt_ms = 25.0f; // Placeholder
            net_metrics.avg_rtt_ms = 30.0f;
            net_metrics.jitter_ms = 5.0f;
            net_metrics.packets_sent = 1500;
            net_metrics.packets_received = 1480;
            net_metrics.packet_loss_percent = 1.3f;
            metrics->updateNetworkMetrics(net_metrics);
            
            // Render
            window.clear(sf::Color::Black);
            
            // TODO: Render game entities here
            // For now just show a message
            sf::Font font;
            if (font.loadFromFile("Assets/arial/ARIAL.TTF")) {
                sf::Text text;
                text.setFont(font);
                text.setString("R-Type Game Client\nConnected to server\nPress M for metrics");
                text.setCharacterSize(30);
                text.setFillColor(sf::Color::White);
                text.setPosition(400, 300);
                window.draw(text);
            }
            
            // Render metrics overlay
            metrics->render();
            
            window.display();
            
            // Cap to ~60 FPS
            sf::sleep(sf::milliseconds(16));
        }
        
        // Cleanup
        std::cout << "[GAME CLIENT] Shutting down..." << std::endl;
        io_context.stop();
        if (net_thread.joinable()) {
            net_thread.join();
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[GAME CLIENT] Exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
