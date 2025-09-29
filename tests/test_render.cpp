#include <SFML/Graphics.hpp>
#include "../GameEngine/Graphic/Components/hpp/Transform.hpp"
#include "../GameEngine/Graphic/Components/hpp/Drawable.hpp"
#include "../GameEngine/Graphic/Components/hpp/Controllable.hpp"
#include "../GameEngine/Graphic/Systems/hpp/RenderSystem.hpp"
#include "../GameEngine/Graphic/Systems/hpp/InputSystem.hpp" // nouveau

#include <vector>

int main()
{
    sf::RenderWindow window(sf::VideoMode(800, 600), "Test Complet");
    sf::Clock clock;

    // --- Composants ---
    std::vector<component::transform> transforms;
    component::transform t;
    t._x = 400.f;
    t._y = 300.f;
    t._scale_x = 1.f;
    t._scale_y = 1.f;
    t._rotation = 0.f;
    transforms.push_back(t);

    std::vector<component::Drawable> drawables;
    component::Drawable d;
    d.visible = true;
    //d.color = sf::Color::Blue;
    d.texturePath = "assets/player.gif";
    drawables.push_back(d);

    std::vector<component::controllable> controllables;
    component::controllable c;
    c._speed = 200.f;
    c._enabled = true;
    controllables.push_back(c);

    sys::RenderSystem renderer;
    sys::InputSystem input;

    Entity player = 0;
    input.bindKey(player, Action::MoveUp, sf::Keyboard::Up);
    input.bindKey(player, Action::MoveDown, sf::Keyboard::Down);
    input.bindKey(player, Action::MoveLeft, sf::Keyboard::Left);
    input.bindKey(player, Action::MoveRight, sf::Keyboard::Right);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        float dt = clock.restart().asSeconds();

        input.update();
        if (controllables[player]._enabled) {
            if (input.isActionPressed(player, Action::MoveUp))
                transforms[player]._y -= controllables[player]._speed * dt;
            if (input.isActionPressed(player, Action::MoveDown))
                transforms[player]._y += controllables[player]._speed * dt;
            if (input.isActionPressed(player, Action::MoveLeft))
                transforms[player]._x -= controllables[player]._speed * dt;
            if (input.isActionPressed(player, Action::MoveRight))
                transforms[player]._x += controllables[player]._speed * dt;
        }

        window.clear(sf::Color::Black);
        renderer.render(window, transforms, drawables);
        window.display();
    }

    return 0;
}
