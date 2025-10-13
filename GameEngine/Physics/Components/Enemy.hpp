#include "Movement.hpp"
#include "Physics.hpp"
#include "Collider.hpp"
#include "../../Registry/Registry.hpp"
#include "../../Registry/View.hpp"
#include <any>
#include <typeindex>

#ifndef ENEMY_HPP_
    #define ENEMY_HPP_

// class EnemyComponent {
//     public:
//         EnemyComponent(int hp, float speed) : health(hp), moveSpeed(speed) {}
//         int health;
//         float moveSpeed;
// };

class TextureComponent {
    private:
        std::string _path;
    public:
        TextureComponent(std::string const path = "") : _path(path) {}
        std::string getPath() const { return _path; }
        void setPath(std::string const path) { _path = path; }
};

class RectComponent {
    public:
        RectComponent(int x = 0, int y = 0, int w = 0, int h = 0) : _x(x), _y(y), _w(w), _h(h) {}
        int getX() const { return _x; }
        int getY() const { return _y; }
        int getW() const { return _w; }
        int getH() const { return _h; }
        void setRect(int x, int y, int w, int h) {
            _x = x;
            _y = y;
            _w = w;
            _h = h;
        }
    protected:
        int _x;
        int _y;
        int _w;
        int _h;
};

class LifeComponent {
    private:
        int _lives;
    public:
        LifeComponent(int const lives = 1) : _lives(lives) {}
        int getLives() const { return _lives; }
        void setLives(int const lives) { _lives = lives; }
};

class DestroyableComponent {
    public:
        DestroyableComponent() {}
};

class ShootComponent {
    public:
        ShootComponent(){}
};

class ComputerComponent {
    public:
        ComputerComponent() {}
};

class Info {
    public:
        Info(std::type_index index, std::size_t value, std::any data) : _index(index), _value(value), _data(data) {}
        std::type_index _index;
        std::size_t _value;
        std::any _data;    
};

class SpawnObject 
{
    public:
        SpawnObject(registry &r);
        ~SpawnObject() = default;
        std::vector<Info> call_system(registry &r, std::string const texturePath);
};

#endif /* !ENEMY_HPP_ */