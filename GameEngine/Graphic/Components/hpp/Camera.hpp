#ifndef CAMERA_HPP_
#define CAMERA_HPP_

namespace component {
    struct Camera {
        float x;
        float y;
        float zoom;
        unsigned int viewportWidth;
        unsigned int viewportHeight;
        bool active;
    };
}

#endif