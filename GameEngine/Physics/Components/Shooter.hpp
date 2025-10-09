#include "Enemy.hpp"

#ifndef SHOOTER_HPP_
    #define SHOOTER_HPP_

class FireComponent {
    private:
        int _speed;
    public:
        FireComponent(int const speed = 5);
        int getSpeed() const;
        void setSpeed(int const speed);
};

class MvtComponent {
    private:
        float _speed;
    public:
        MvtComponent(float const speed = 1.0f);
        float getSpeed() const;
        void setSpeed(float const speed);
};

class ShootSystem {
    public:
        ShootSystem(registry & r) : _registry(r) {};
        std::vector<std::vector<Info>> callSystem(std::vector<std::any> & params);
    private:
        registry & _registry;
};

#endif /* !SHOOTER_HPP_ */