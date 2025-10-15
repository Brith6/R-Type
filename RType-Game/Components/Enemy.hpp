#ifndef ENEMY_COMPONENT_HPP_
#define ENEMY_COMPONENT_HPP_

namespace game {
    enum class EnemyType {
        BASIC,
        FAST,
        TANK,
        BOSS
    };
    
    struct EnemyComponent {
        EnemyType type;
        int scoreValue;
        float speed;
        
        EnemyComponent() : type(EnemyType::BASIC), scoreValue(100), speed(100.f) {}
        EnemyComponent(EnemyType t, int score, float s) 
            : type(t), scoreValue(score), speed(s) {}
    };
    
    struct MovementPatternComponent {
        enum class Pattern {
            STRAIGHT,
            SINE_WAVE,
            ZIGZAG,
            CIRCLE
        };
        
        Pattern pattern;
        float amplitude;
        float frequency;
        float timer;
        
        MovementPatternComponent() 
            : pattern(Pattern::STRAIGHT), amplitude(0.f), 
              frequency(0.f), timer(0.f) {}
    };
}

#endif
