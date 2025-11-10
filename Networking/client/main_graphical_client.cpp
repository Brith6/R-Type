/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** main_graphical_client - Full graphical lobby client with SFML
*/

#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <boost/asio.hpp>
#include "ClientHub.hpp"
#include "ClientRoom.hpp"
#include "../../RType-Game/States/LobbyState.hpp"

// Simple SFML Graphics Backend for testing
class SFMLGraphicsBackend : public graphics::IGraphicsBackend {
public:
    SFMLGraphicsBackend(sf::RenderWindow& window) 
        : _window(window), _isInit(true) {}
    
    // Window management
    void init(unsigned int width, unsigned int height, const std::string& title) override {
        // Window already created, just mark as initialized
        _isInit = true;
    }
    
    bool isOpen() const override {
        return _window.isOpen();
    }
    
    void pollEvents() override {
        // Events are polled in main loop
    }
    
    void clear(unsigned char r, unsigned char g, unsigned char b) override {
        _window.clear(sf::Color(r, g, b));
    }
    
    void display() override {
        _window.display();
    }
    
    void shutdown() override {
        _window.close();
    }
    
    // Texture management
    void* loadTexture(const std::string& path) override {
        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromFile(path)) {
            std::cerr << "[Backend] Failed to load texture: " << path << std::endl;
            return nullptr;
        }
        _textures.push_back(std::move(texture));
        return _textures.back().get();
    }
    
    void unloadTexture(void* texture) override {
        // For simplicity, we keep textures until shutdown
        // In production, you'd find and erase from _textures
    }
    
    // Sprite drawing
    void drawSprite(
        void* texture,
        float x, float y,
        float rotation,
        float scaleX, float scaleY,
        const component::Color& tint,
        const component::Rect* textureRect) override {
        
        if (!texture) return;
        
        sf::Sprite sprite;
        sprite.setTexture(*static_cast<sf::Texture*>(texture));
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
        
        _window.draw(sprite);
    }
    
    // Font management
    void* loadFont(const std::string& path, unsigned int fontSize) override {
        auto font = std::make_unique<sf::Font>();
        if (!font->loadFromFile(path)) {
            std::cerr << "[Backend] Failed to load font: " << path << std::endl;
            return nullptr;
        }
        _fonts.push_back(std::move(font));
        return _fonts.back().get();
    }
    
    void unloadFont(void* font) override {
        // For simplicity, we keep fonts until shutdown
    }
    
    // Text drawing
    void drawText(
        void* font,
        const std::string& text,
        float x, float y,
        const component::Color& color,
        float rotation,
        float scaleX,
        float scaleY) override {
        
        if (!font) return;
        
        sf::Text sfText;
        sfText.setFont(*static_cast<sf::Font*>(font));
        sfText.setString(text);
        sfText.setCharacterSize(24);
        sfText.setFillColor(sf::Color(color.r, color.g, color.b, color.a));
        sfText.setPosition(x, y);
        sfText.setRotation(rotation);
        sfText.setScale(scaleX, scaleY);
        
        _window.draw(sfText);
    }
    
    // Text measurements
    float getTextWidth(void* font, const std::string& text) override {
        if (!font) return 0.0f;
        
        sf::Text sfText;
        sfText.setFont(*static_cast<sf::Font*>(font));
        sfText.setString(text);
        sfText.setCharacterSize(24);
        
        return sfText.getLocalBounds().width;
    }
    
    float getTextHeight(void* font, const std::string& text) override {
        if (!font) return 0.0f;
        
        sf::Text sfText;
        sfText.setFont(*static_cast<sf::Font*>(font));
        sfText.setString(text);
        sfText.setCharacterSize(24);
        
        return sfText.getLocalBounds().height;
    }
    
    // Mouse position
    void getMousePosition(int& x, int& y) const override {
        sf::Vector2i mousePos = sf::Mouse::getPosition(_window);
        x = mousePos.x;
        y = mousePos.y;
    }
    
private:
    sf::RenderWindow& _window;
    bool _isInit;
    std::vector<std::unique_ptr<sf::Font>> _fonts;
    std::vector<std::unique_ptr<sf::Texture>> _textures;
};

int main(int argc, char** argv) {
    std::cout << "=== R-TYPE GRAPHICAL LOBBY CLIENT ===" << std::endl;
    
    // Parse command line arguments
    std::string serverHost = "127.0.0.1";
    unsigned short serverPort = 4242;
    
    if (argc > 1) {
        serverPort = static_cast<unsigned short>(std::stoi(argv[1]));
        std::cout << "Using server port: " << serverPort << std::endl;
    } else {
        std::cout << "Usage: " << argv[0] << " <server_port>" << std::endl;
        std::cout << "Using default port: " << serverPort << std::endl;
    }
    
    // Create SFML window
    sf::RenderWindow window(sf::VideoMode(1280, 720), "R-Type Lobby");
    window.setFramerateLimit(60);
    
    // Create graphics backend
    auto backend = std::make_unique<SFMLGraphicsBackend>(window);
    
    // Create networking
    boost::asio::io_context io_context;
    auto hub = std::make_shared<ClientHub>(io_context);
    
    // Connect to server
    std::cout << "[Client] Connecting to " << serverHost << ":" << serverPort << "..." << std::endl;
    if (!hub->connect(serverHost, serverPort)) {
        std::cerr << "[Client] Failed to connect to server!" << std::endl;
        return 1;
    }
    std::cout << "[Client] Connected!" << std::endl;
    
    // Login
    std::cout << "[Client] Logging in..." << std::endl;
    hub->login("GraphicalPlayer", "password123");
    
    // Wait a bit for login response
    for (int i = 0; i < 20; i++) {
        hub->update();
        io_context.poll();
        sf::sleep(sf::milliseconds(50));
    }
    
    // Create lobby state
    auto lobbyState = std::make_unique<LobbyState>(hub, backend.get());
    lobbyState->enter();
    
    std::cout << "[Client] Entering lobby..." << std::endl;
    
    // Main loop
    sf::Clock clock;
    bool running = true;
    
    while (running && window.isOpen()) {
        // Handle events
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                running = false;
            }
            
            if (event.type == sf::Event::KeyPressed) {
                // Pass key to lobby state
                lobbyState->handleKeyPress(event.key.code);
                
                // ESC to quit
                if (event.key.code == sf::Keyboard::Escape) {
                    running = false;
                }
            }
        }
        
        // Update networking
        hub->update();
        io_context.poll();
        
        // Update game state
        float deltaTime = clock.restart().asSeconds();
        lobbyState->update(deltaTime);
        
        // Check if should join room
        if (lobbyState->shouldJoinRoom()) {
            auto [roomId, roomPort] = lobbyState->getRoomToJoin();
            std::cout << "[Client] Should join room " << roomId << " on port " << roomPort << std::endl;
            
            // Break out of lobby to launch game
            std::cout << "[Client] Exiting lobby to launch game on port " << roomPort << std::endl;
            break;
        }
        
        // Render
        lobbyState->render();
        
        // Small sleep to avoid hogging CPU
        sf::sleep(sf::milliseconds(1));
    }
    
    // If we broke out of lobby, start the game
    if (lobbyState->shouldJoinRoom()) {
        auto [roomId, roomPort] = lobbyState->getRoomToJoin();
        std::cout << "[Client] Launching game on port " << roomPort << std::endl;
        
        // Disconnect from lobby hub
        hub->disconnect();
        
        // Create NEW io_context for game (separate from lobby)
        boost::asio::io_context game_io_context;
        
        // Create ClientRoom to connect to the game server
        std::cout << "[Client] Creating ClientRoom..." << std::endl;
        auto clientRoom = std::make_unique<ClientRoom>(game_io_context, "localhost", roomPort);
        
        std::cout << "[Client] Starting game loop..." << std::endl;
        std::cout << "[Client] ***EXPECTED: [CLIENT ROOM] Sent initial INPUT packet***" << std::endl;
        sf::Clock gameClock;
        
        // Simple game loop for now
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                }
            }
            
            // Update networking (this will poll UDP packets)
            game_io_context.poll();
            
            // TODO: Add actual game rendering here
            window.clear(sf::Color::Black);
            window.display();
            
            sf::sleep(sf::milliseconds(16));  // ~60 FPS
        }
    }
    
    // Cleanup
    std::cout << "[Client] Disconnecting..." << std::endl;
    hub->disconnect();
    window.close();
    
    std::cout << "=== CLIENT SHUTDOWN ===" << std::endl;
    return 0;
}
