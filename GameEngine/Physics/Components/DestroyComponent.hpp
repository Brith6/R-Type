#include "Obtain.hpp"

class  DestroySystem {
    public:
        DestroySystem() = default;
        ~DestroySystem() = default;
        void call_system(registry &r, float deltaTime);
};
