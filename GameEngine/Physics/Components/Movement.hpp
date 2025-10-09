#pragma once

#ifndef MOVEMENT_HPP_
    #define MOVEMENT_HPP_

    struct PositionComponent {
    float x;
    float y;
};

struct VelocityComponent {
    float vx;
    float vy;
};

struct AccelerationComponent {
    float ax;
    float ay;
};

#endif