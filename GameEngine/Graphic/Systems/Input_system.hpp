#ifndef INPUTSYSTEM_HPP_
#define INPUTSYSTEM_HPP_

class registry;

namespace sys {
    class InputSystem {
    public:
        void processInput(registry& reg);
    };
}

#endif