#include "Input_system.hpp"
#include "InputManager.hpp"
#include "../Components/hpp/Transform.hpp"
#include "../Components/hpp/Controllable.hpp"
//#include "../../Registry/RegistryImpl.hpp"

namespace sys {

void InputSystem::processInput(registry& reg) {
    input::InputManager& inputMgr = input::InputManager::getInstance();
    inputMgr.update();
    
    // Le système ne fait QUE mettre à jour l'état des inputs
    // Il n'applique AUCUN comportement
}

}

extern "C" {
    void set_input_backend(input::IInputBackend* backend) {
        input::InputManager::getInstance().setBackend(backend);
    }
    
    void register_systems(registry& reg) {
        reg.add_system([](registry& r) {
            static sys::InputSystem inputSys;
            inputSys.processInput(r);
        });
    }
}