#ifndef MENUSTATE_HPP_
#define MENUSTATE_HPP_

#include "GameStateManager.hpp"
#include "../../GameEngine/Registry/Registry.hpp"
#include "../../GameEngine/Graphic/back_lib/IGraphicsBackend.hpp"
#include "../../GameEngine/Graphic/Systems/InputManager.hpp"
#include <vector>
#include <string>

class MenuState : public IState {
private:
    registry& _registry;
    graphics::IGraphicsBackend* _backend;
    GameState _nextState;
    
    registry::entity_t _backgroundEntity;
    std::vector<registry::entity_t> _buttonEntities;
    std::vector<registry::entity_t> _textEntities;
    
    int _selectedButton;
    std::vector<std::string> _menuOptions;
    
    void createMenuUI();
    void updateSelection();
    void cleanupMenu();

public:
    MenuState(registry& reg, graphics::IGraphicsBackend* backend);
    void enter() override;
    void exit() override;
    void update(float deltaTime) override;
    void render() override;
    GameState getNextState() const override;
};

#endif
