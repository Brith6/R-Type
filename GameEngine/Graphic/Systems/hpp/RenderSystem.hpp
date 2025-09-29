#ifndef RENDERSYSTEM_HPP_
#define RENDERSYSTEM_HPP_

#include <SFML/Graphics.hpp>
#include <vector>
#include "../../Components/hpp/Drawable.hpp"
#include "../../Components/hpp/Transform.hpp"

namespace sys {
    class RenderSystem {
    public:
        void render(
            sf::RenderWindow &window,
            const std::vector<component::transform> &transforms,
            const std::vector<component::Drawable> &drawables
        );
    };
}

#endif /* !RENDERSYSTEM_HPP_ */

