#ifndef RENDERSYSTEM_HPP_
#define RENDERSYSTEM_HPP_

class registry;

namespace sys {
    class RenderSystem {
    public:
        void render(registry& reg);
    };
}

#endif