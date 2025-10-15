/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** Transform
*/

#ifndef TRANSFORM_HPP_
#define TRANSFORM_HPP_

namespace component {
    struct transform {
        float _x;
        float _y;
        float _rotation;
        float _scale_x;
        float _scale_y;
        
        // Constructeur par défaut
        transform() : _x(0), _y(0), _rotation(0), _scale_x(1), _scale_y(1) {}
        
        // Constructeur avec paramètres
        transform(float x, float y, float rot, float sx, float sy)
            : _x(x), _y(y), _rotation(rot), _scale_x(sx), _scale_y(sy) {}
    };
}

#endif /* !TRANSFORM_HPP_ */
