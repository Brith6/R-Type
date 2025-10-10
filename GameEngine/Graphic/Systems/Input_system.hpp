#ifndef INPUTSYSTEM_HPP_
#define INPUTSYSTEM_HPP_

#include "../../Registry/Registry.hpp" 

namespace sys {
    class InputSystem {
    public:
        void processInput(registry& reg);
    };
}

#endif