#include "Obtain.hpp"

#ifndef DESTROYCOMPONENT_HPP_
    #define DESTROYCOMPONENT_HPP_

class  DestroySystem {
    public:
        DestroySystem() = default;
        ~DestroySystem() = default;
        void call_system(registry &r, float deltaTime);
};

#endif