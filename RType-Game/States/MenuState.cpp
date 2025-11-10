#include "MenuState.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../../GameEngine/Graphic/Components/hpp/Text.hpp"
#include <iostream>

MenuState::MenuState(registry& reg, graphics::IGraphicsBackend* backend) 
    : _registry(reg), _backend(backend), _nextState(GameState::MENU), 
      _selectedButton(0), _backgroundEntity(0) {
    _menuOptions = {"START GAME", "SETTINGS", "QUIT"};
}

void MenuState::createMenuUI() {
    std::cout << "\n[MenuState] ========== Creating Menu UI ==========" << std::endl;
    std::cout << "[MenuState] Setting up window dimensions..." << std::endl;
    
    float windowWidth = 1200.f;
    float windowHeight = 800.f;
    
    
    _backgroundEntity = _registry.spawn_entity();
    _registry.emplace_component<component::transform>(_backgroundEntity, 0.f, 0.f, 0.f, 4.f, 4.f);
    
    component::Drawable bg;
    bg.texturePath = "Assets/Textures/background_1.png";
    bg.tint = {255, 255, 255, 255};
    bg.visible = true;
    bg.layer = 0;
    bg.isAnimated = false;
    bg.hasTextureRect = false;
    bg.originX = 0.f;
    bg.originY = 0.f;
    bg.flipHorizontal = false;
    bg.flipVertical = false;
    _registry.emplace_component<component::Drawable>(_backgroundEntity, bg);
    
    
    auto logoEntity = _registry.spawn_entity();
    float logoScale = 0.5f;
    float logoWidth = 450.f * logoScale;  
    float logoX = (windowWidth - logoWidth) / 2.5f;  
    _registry.emplace_component<component::transform>(logoEntity, logoX, 50.f, 0.f, logoScale, logoScale);
    
    component::Drawable logo;
    logo.texturePath = "Assets/Textures/R-Type.png";
    logo.tint = {255, 255, 255, 255};
    logo.visible = true;
    logo.layer = 2;
    logo.isAnimated = false;
    logo.hasTextureRect = false;
    logo.originX = 0.f;
    logo.originY = 0.f;
    logo.flipHorizontal = false;
    logo.flipVertical = false;
    _registry.emplace_component<component::Drawable>(logoEntity, logo);
    _textEntities.push_back(logoEntity);
    std::cout << "[MenuState] Logo created at " << logoX << ",50 (centered)" << std::endl;
    
    
    float buttonScale = 0.4f;
    
    
    float buttonBaseWidth = 800.f;  
    float buttonBaseHeight = 200.f; 
    
    
    float finalButtonWidth = buttonBaseWidth * buttonScale;  
    float finalButtonHeight = buttonBaseHeight * buttonScale; 
    
    
    float centerX = windowWidth / 2.f;
    float centerY = windowHeight / 2.f;
    
    
    float startY = centerY - (finalButtonHeight * 0.5f); 
    float spacing = 100.f;
    
    std::cout << "[MenuState] Button dimensions: " << finalButtonWidth << "x" << finalButtonHeight << std::endl;
    std::cout << "[MenuState] Center position: " << centerX << "," << centerY << std::endl;
    
    for (size_t i = 0; i < _menuOptions.size(); ++i) {
        float buttonY = startY + i * spacing;
        float buttonX = centerX - (finalButtonWidth / 2.f);
        
        std::cout << "[MenuState] Button " << i << " at: " << buttonX << "," << buttonY << std::endl;
        
        
        auto buttonEntity = _registry.spawn_entity();
        _registry.emplace_component<component::transform>(
            buttonEntity, buttonX, buttonY, 0.f, buttonScale, buttonScale
        );
        
        component::Drawable buttonDrawable;
        buttonDrawable.texturePath = "Assets/Textures/button.png";
        buttonDrawable.tint = (i == static_cast<size_t>(_selectedButton)) ? 
            component::Color{100, 255, 100, 255} : 
            component::Color{180, 180, 180, 255};
        buttonDrawable.visible = true;
        buttonDrawable.layer = 1;
        buttonDrawable.isAnimated = false;
        buttonDrawable.hasTextureRect = false;
        buttonDrawable.originX = 0.f;
        buttonDrawable.originY = 0.f;
        buttonDrawable.flipHorizontal = false;
        buttonDrawable.flipVertical = false;
        _registry.emplace_component<component::Drawable>(buttonEntity, buttonDrawable);
        _buttonEntities.push_back(buttonEntity);
        
        
        auto textEntity = _registry.spawn_entity();
        
        
        
        float charWidth = 18.f;  
        float estimatedTextWidth = _menuOptions[i].length() * charWidth;
        
        
        float textX = buttonX + (finalButtonWidth / 2.5f) - (estimatedTextWidth / 2.f);
        float textY = buttonY + (finalButtonHeight / 1.7f) - 18.f;
        
        _registry.emplace_component<component::transform>(
            textEntity, textX, textY, 0.f, 1.f, 1.f
        );
        
        component::Text buttonText;
        buttonText.content = _menuOptions[i];
        buttonText.fontPath = "Assets/arial/ARIAL.TTF";
        buttonText.fontSize = 36;
        buttonText.color = (i == static_cast<size_t>(_selectedButton)) ? 
            component::Color{255, 255, 255, 255} : 
            component::Color{220, 220, 220, 255};
        buttonText.visible = true;
        buttonText.layer = 3;
        _registry.emplace_component<component::Text>(textEntity, buttonText);
        _textEntities.push_back(textEntity);
        
        std::cout << "[MenuState] Text '" << _menuOptions[i] << "' at " << textX << "," << textY 
                  << " (button center: " << (buttonX + finalButtonWidth/2.f) << ")" << std::endl;
    }
    
    std::cout << "[MenuState] Menu UI created with " << _buttonEntities.size() << " buttons" << std::endl;
}

void MenuState::updateSelection() {
    std::cout << "[MenuState] Updating selection to: " << _selectedButton << std::endl;
    
    
    for (size_t i = 0; i < _buttonEntities.size(); ++i) {
        auto* drawable = _registry.get_components<component::Drawable>().get_ptr(_buttonEntities[i]);
        
        bool isSelected = (static_cast<int>(i) == _selectedButton);
        
        if (drawable) {
            drawable->tint = isSelected ? 
                component::Color{100, 255, 100, 255} : 
                component::Color{180, 180, 180, 255};
            std::cout << "  Button " << i << " color updated: " << (isSelected ? "GREEN" : "GRAY") << std::endl;
        } else {
            std::cout << "  ERROR: Button " << i << " drawable is NULL!" << std::endl;
        }
    }
    
    
    for (size_t i = 0; i < _buttonEntities.size(); ++i) {
        size_t textIndex = i + 1; 
        if (textIndex < _textEntities.size()) {
            auto* text = _registry.get_components<component::Text>().get_ptr(_textEntities[textIndex]);
            if (text) {
                bool isSelected = (static_cast<int>(i) == _selectedButton);
                text->color = isSelected ? 
                    component::Color{255, 255, 255, 255} : 
                    component::Color{220, 220, 220, 255};
                std::cout << "  Text " << i << " color updated: " << (isSelected ? "WHITE" : "GRAY") << std::endl;
            } else {
                std::cout << "  ERROR: Text " << textIndex << " is NULL!" << std::endl;
            }
        }
    }
}

void MenuState::cleanupMenu() {
    std::cout << "[MenuState] Cleaning up menu..." << std::endl;
    
    try {
        if (_backgroundEntity != 0) {  // Assuming 0 is an invalid entity
            _registry.kill_entity(_backgroundEntity);
        }
        
        for (auto entity : _buttonEntities) {
            if (entity != 0) {
                _registry.kill_entity(entity);
            }
        }
        
        for (auto entity : _textEntities) {
            if (entity != 0) {
                _registry.kill_entity(entity);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Warning during menu cleanup: " << e.what() << std::endl;
    }
    
    _buttonEntities.clear();
    _textEntities.clear();
    _backgroundEntity = 0;
}

void MenuState::enter() {
    std::cout << "[MenuState] Entering menu..." << std::endl;
    
    // Ensure all required components are registered
    try {
        _registry.register_components<component::transform>();
        _registry.register_components<component::Drawable>();
        _registry.register_components<component::Text>();
    } catch (const std::exception& e) {
        std::cerr << "Warning: Component already registered: " << e.what() << std::endl;
    }
    
    _selectedButton = 0;
    _nextState = GameState::MENU;
    createMenuUI();
}

void MenuState::exit() {
    std::cout << "[MenuState] Exiting menu..." << std::endl;
    cleanupMenu();
}

void MenuState::update(float deltaTime) {
    (void)deltaTime;
    
    input::InputManager& inputMgr = input::InputManager::getInstance();
    
    
    static bool wasUpPressed = false;
    static bool wasDownPressed = false;
    static bool wasEnterPressed = false;
    
    bool isUpPressed = inputMgr.isActionPressed("MoveUp");
    bool isDownPressed = inputMgr.isActionPressed("MoveDown");
    bool isEnterPressed = inputMgr.isKeyPressed(input::Key::Enter);
    
    
    bool upJustPressed = isUpPressed && !wasUpPressed;
    bool downJustPressed = isDownPressed && !wasDownPressed;
    bool enterJustPressed = isEnterPressed && !wasEnterPressed;
    
    if (upJustPressed) {
        std::cout << "[MenuState] MoveUp detected!" << std::endl;
        _selectedButton--;
        if (_selectedButton < 0) _selectedButton = _menuOptions.size() - 1;
        updateSelection();
        std::cout << "[MenuState] Selected: " << _menuOptions[_selectedButton] << std::endl;
    }
    
    if (downJustPressed) {
        std::cout << "[MenuState] MoveDown detected!" << std::endl;
        _selectedButton++;
        if (_selectedButton >= static_cast<int>(_menuOptions.size())) 
            _selectedButton = 0;
        updateSelection();
        std::cout << "[MenuState] Selected: " << _menuOptions[_selectedButton] << std::endl;
    }
    
    if (enterJustPressed) {
        std::cout << "\n========================================" << std::endl;
        std::cout << "[MenuState] ENTER detected!" << std::endl;
        std::cout << "[MenuState] BUTTON PRESSED: " << _menuOptions[_selectedButton] << std::endl;
        std::cout << "========================================\n" << std::endl;
        
        switch (_selectedButton) {
            case 0:
                std::cout << "[MenuState] >>> LAUNCHING GAME <<<" << std::endl;
                _nextState = GameState::PLAYING;
                break;
            case 1:
                std::cout << "[MenuState] >>> OPENING SETTINGS <<<" << std::endl;
                _nextState = GameState::SETTINGS;
                break;
            case 2:
                std::cout << "[MenuState] >>> QUITTING GAME <<<" << std::endl;
                _nextState = GameState::QUIT;
                break;
        }
    }
    
    
    wasUpPressed = isUpPressed;
    wasDownPressed = isDownPressed;
    wasEnterPressed = isEnterPressed;
}

void MenuState::render() {
    // Clear screen
    _backend->clear(20, 20, 40);
    
    // Render background
    auto& transforms = _registry.get_components<component::transform>();
    auto& drawables = _registry.get_components<component::Drawable>();
    
    if (_backgroundEntity != 0) {
        auto* transform = transforms.get_ptr(_backgroundEntity);
        auto* drawable = drawables.get_ptr(_backgroundEntity);
        if (transform && drawable && drawable->visible) {
            _backend->drawSprite(
                _backend->loadTexture(drawable->texturePath),
                transform->_x, transform->_y,
                transform->_rotation,
                transform->_scale_x, transform->_scale_y,
                drawable->tint,
                nullptr
            );
        }
    }
    
    // Render buttons
    for (auto entity : _buttonEntities) {
        auto* transform = transforms.get_ptr(entity);
        auto* drawable = drawables.get_ptr(entity);
        if (transform && drawable && drawable->visible) {
            _backend->drawSprite(
                _backend->loadTexture(drawable->texturePath),
                transform->_x, transform->_y,
                transform->_rotation,
                transform->_scale_x, transform->_scale_y,
                drawable->tint,
                nullptr
            );
        }
    }
    
    // Render text
    auto& texts = _registry.get_components<component::Text>();
    for (auto entity : _textEntities) {
        auto* transform = transforms.get_ptr(entity);
        auto* text = texts.get_ptr(entity);
        if (transform && text) {
            _backend->drawText(
                _backend->loadFont(text->fontPath, 24),
                text->content,
                transform->_x, transform->_y,
                text->color,
                transform->_rotation,
                transform->_scale_x,
                transform->_scale_y
            );
        }
    }
    
    _backend->display();
}

GameState MenuState::getNextState() const {
    return _nextState;
}
