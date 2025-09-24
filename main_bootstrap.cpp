/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** main_bootstrap
*/

#include "Include/R-Type.hpp"

namespace component {

    class pixel {
        public:
            pixel(float x, float y);
            float _x;
            float _y;
    };

    pixel::pixel(float x, float y)
    {
        _x = x;
        _y = y;
    }

    class map {
        public:
            map(int x, int y);
            int _x;
            int _y;
            std::map<std::pair<int, int>, std::vector<std::size_t>> _list_pixels;
    };

    map::map(int x, int y)
    {
        _x = x;
        _y = y;

        for (int i = 0; i < _x; i++)
            for (int j = 0; j < _y; j++)
                _list_pixels[std::pair(i, j)];
    }

    struct position {
        float _x;
        float _y;
    };

    struct acceleration {
        float _accelaration;
    };
    
    struct velocity {
        float _velocity;
        float _delta_time;
    };
    
    class drawable {
        public:
            drawable() = default;
            ~drawable() = default;
            void display_rectangle();
            void display_circle();
            void update_position_rectangle(float x, float y);
            void update_position_circle(float x, float y);
            sf::RectangleShape getRectangle() const;
            sf::CircleShape getCircle() const;

        private:
            sf::RectangleShape _rectangle;
            sf::CircleShape _circle;
    };

    void drawable::display_rectangle()
    {
        sf::RectangleShape square(sf::Vector2f(50.0f, 50.0f));
    
        square.setFillColor(sf::Color::Blue);
        _rectangle = square;
        return;
    }

    void drawable::display_circle()
    {
        sf::CircleShape circle(50.0f);
    
        circle.setFillColor(sf::Color::Blue);
        _circle = circle;
        return;
    }

    void drawable::update_position_rectangle(float x, float y)
    {
        _rectangle.setPosition(x, y);
        return;
    }

    void drawable::update_position_circle(float x, float y)
    {
        _circle.setPosition(x, y);
        return;
    }

    sf::RectangleShape drawable::getRectangle() const
    {
        return _rectangle;
    }

    sf::CircleShape drawable::getCircle() const
    {
        return _circle;
    }

    class controllable {
        public:
            controllable() = default;
            ~controllable() = default;
            void control(float x, float y);
        private:
    };

    void controllable::control(float x, float y)
    {
        return;
    }
}

namespace systems {

    void position_system(registry &r)
    {
        auto &position = r.get_components<component::position>();
        auto &velocity = r.get_components<component::velocity>();

        for (std::size_t i = 0; i < position.size(); i++) {
            auto p = position.get_ptr(i);
            auto v = velocity.get_ptr(i);

            if (p && v) {
                p->_x += v->_velocity * v->_delta_time;
                p->_y += v->_velocity * v->_delta_time;
                std::cout << "entity : " << i << " p->_x = [" << int(p->_x) << "] p->_y  = [" << int(p->_y) << "]" << std::endl;
            }
        }
        return;
    }

    void collision_system(registry &r)
    {
        auto &map = r.get_components<component::map>();
        auto &acceleration = r.get_components<component::acceleration>();
        auto m = map.get_ptr(0);

        if (!m)
            return;
        for (auto &kv : m->_list_pixels)
            kv.second.clear();
        auto &positions = r.get_components<component::position>();
        for (std::size_t i = 0; i < positions.size(); i++) {
            auto p = positions.get_ptr(i);
            if (p) {
                m->_list_pixels[{int(p->_x), int(p->_y)}].push_back(i);
            }
        }
        for (auto &[coor, entities] : m->_list_pixels) {
            if (entities.size() >= 2) {
                std::cout << "Collision sur " << coor.first << "," << coor.second << std::endl;
                for (auto entity : entities) {
                    std::cout << "yessssssssssssssssssssssssssssssssssssss" << entities.size() << std::endl;
                    auto a = acceleration.get_ptr(entity);
                    if (a) {
                        a->_accelaration *= -1;
                    }
                }
            }
        }
        return;
    }

    void accelaration_system(registry &r)
    {
        auto &velocity = r.get_components<component::velocity>();
        auto &acceleration = r.get_components<component::acceleration>();

        for (std::size_t i = 0; i < velocity.size(); i++) {
            auto v = velocity.get_ptr(i);
            auto a = acceleration.get_ptr(i);

            if (v || a) {
                v->_velocity += a->_accelaration * v->_delta_time;
                std::cout << "entity : " << i << " v->_velocity = [" << v->_velocity << "] a->_accelaration  = [" << a->_accelaration << "]" << std::endl;
            }
        }
        return;
    }
    
    void control_system(registry &r)
    {
        return;
    }
    
    void draw_system(registry &r)
    {
        auto &position = r.get_components<component::position>();
        auto &drawable = r.get_components<component::drawable>();

        auto d = drawable.get_ptr(1);
        auto p = position.get_ptr(1);
            if (d && p) {
                d->display_circle();
                d->update_position_circle(p->_x, p->_y);
            }
        for (std::size_t i = 2; i < position.size(); i++) {
        // for (std::size_t i = 0; i < position.size(); i++) {
            auto d = drawable.get_ptr(i);
            auto p = position.get_ptr(i);
            if (d && p) {
                d->display_rectangle();
                d->update_position_rectangle(p->_x, p->_y);
                // d->display_circle();
                // d->update_position_circle(p->_x, p->_y);
            }
        }
        return;
    }

    void graphic_system(registry &r)
    {
        auto const &drawable = r.get_components<component::drawable>();
        auto &map = r.get_components<component::map>();

        auto m = map.get_ptr(0);
        if (!m)
            return;
        sf::RenderWindow window(sf::VideoMode(m->_x, m->_y), "Game Engine {EPITECH.}");
        while (window.isOpen()) {
            systems::accelaration_system(r);
            systems::position_system(r);
            systems::draw_system(r);
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed)
                    window.close();
            }
            window.clear(sf::Color::Black);
            for (auto &object : drawable)
                if (object.has_value()) {
                    window.draw(object.value().getRectangle());
                    window.draw(object.value().getCircle());
                }
            window.display();
        }
        return;
    }
}

void game(void)
{
    registry r;
    r.register_components<component::position>();
    r.register_components<component::velocity>();

    r.register_components<component::drawable>();

    r.register_components<component::controllable>();
    r.register_components<component::acceleration>();
    r.register_components<component::map>();
    r.add_system(systems::accelaration_system);
    r.add_system(systems::position_system);
    r.add_system(systems::collision_system);
    r.add_system(systems::draw_system);
    r.add_system(systems::graphic_system);

    /*----*/

    auto &c_position = r.get_components<component::position>();
    auto &c_velocity = r.get_components<component::velocity>();
    auto &c_drawable = r.get_components<component::drawable>();
    auto &c_controllable = r.get_components<component::controllable>();
    auto &c_acceleration = r.get_components<component::acceleration>();
    auto &c_map = r.get_components<component::map>();

    std::size_t entity0 = r.spawn_entity();
    std::cout << "entity: " << entity0 << std::endl;
    component::map d0 = {800, 800};
    c_map.insert_at(entity0, d0);

    std::size_t entity1 = r.spawn_entity();
    std::cout << "entity: " << entity1 << std::endl;
    component::drawable d1;
    c_drawable.insert_at(entity1, d1);
    component::position p1 = {0.0f, 0.0f};
    c_position.insert_at(entity1, p1);
    component::velocity v1 = {0.0f, 0.01f};
    c_velocity.insert_at(entity1, v1);
    component::controllable c1;
    c_controllable.insert_at(entity1, c1);
    component::acceleration a1 = {0.4f};
    c_acceleration.insert_at(entity1, a1);

    std::size_t entity2 = r.spawn_entity();
    std::cout << "entity: " << entity2 << std::endl;
    component::drawable d2;
    c_drawable.insert_at(entity2, d2);
    component::position p2 = {100.0f, 200.0f};
    c_position.insert_at(entity2, p2);
    component::acceleration a2 = {-0.4f};
    c_acceleration.insert_at(entity2, a2);
    component::velocity v2 = {0.0f, 0.01f};
    c_velocity.insert_at(entity2, v2);

    std::size_t entity3 = r.spawn_entity();
    std::cout << "entity: " << entity3 << std::endl;
    component::drawable d3;
    c_drawable.insert_at(entity3, d3);
    component::position p3 = {600.0f, 400.0f};
    c_position.insert_at(entity3, p3);
    component::acceleration a3 = {-0.4f};
    c_acceleration.insert_at(entity3, a3);
    component::velocity v3 = {0.0f, 0.01f};
    c_velocity.insert_at(entity3, v3);

    std::size_t entity4 = r.spawn_entity();
    std::cout << "entity: " << entity4 << std::endl;
    c_velocity.insert_at(entity4, {0.0f});
    component::drawable d4;
    c_drawable.insert_at(entity4, d4);
    component::position p4 = {800.0f, 800.0f};
    c_position.insert_at(entity4, p4);
    component::velocity v4 = {0.0f, 0.01f};
    c_velocity.insert_at(entity4, v4);
    component::controllable c4;
    c_controllable.insert_at(entity4, c4);
    component::acceleration a4 = {-0.4f};
    c_acceleration.insert_at(entity4, a4);

    /*----*/

    // r.kill_entity(0);
    // r.kill_entity(1);
    // r.kill_entity(2);
    // r.kill_entity(3);
    // r.kill_entity(4);
    r.run_systems();
}

int main(int ac, char **av)
{
    game();
    return 0;
}
