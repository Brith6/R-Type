#ifndef PLAYER_HPP_
#define PLAYER_HPP_

namespace game {
    struct PlayerComponent {
        int lives;
        float speed;
        
        PlayerComponent() : lives(3), speed(200.f) {}
        PlayerComponent(int l, float s) : lives(l), speed(s) {}
    };
}

#endif
