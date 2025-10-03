#include "Input_system.hpp"
#include "../Components/hpp/Transform.hpp"
#include "../Components/hpp/Controllable.hpp"
#include "../../Registry/RegistryImpl.hpp"
#include <SFML/Window.hpp>

namespace sys {

void InputSystem::processInput(registry& reg) {
    auto& transforms = reg.get_components<component::transform>();
    auto& controllables = reg.get_components<component::controllable>();
    
    size_t minSize = std::min(transforms.size(), controllables.size());
    
    for (size_t i = 0; i < minSize; ++i) {
        if (!transforms.has(i) || !controllables.has(i))
        continue;
        
        auto& t = transforms[i];
        auto& c = controllables[i];
        
        if (!c._enabled)
            continue;
        
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z))
            t._y -= c._speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
            t._y += c._speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Q))
            t._x -= c._speed;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
            t._x += c._speed;
    }
}

}

extern "C" {
    void register_systems(registry& reg) {   // <- pluriel
        reg.add_system([](registry& r) {
            static sys::InputSystem inputSys;
            inputSys.processInput(r);
        });
    }
}
