#ifndef PROJECTILE_HPP_
#define PROJECTILE_HPP_

namespace game {
    enum class ProjectileType {
        PLAYER_BASIC,
        PLAYER_LASER,
        PLAYER_MISSILE,
        ENEMY_BASIC,
        ENEMY_LASER
    };
    
    struct ProjectileComponent {
        ProjectileType type;
        float speed;
        int damage;
        bool fromPlayer;
        
        ProjectileComponent() 
            : type(ProjectileType::PLAYER_BASIC), speed(400.f), 
              damage(1), fromPlayer(true) {}
        
        ProjectileComponent(ProjectileType t, float s, int d, bool player)
            : type(t), speed(s), damage(d), fromPlayer(player) {}
    };
}

#endif
