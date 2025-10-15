#ifndef BACKENDFACTORY_HPP_
#define BACKENDFACTORY_HPP_

#include "IGraphicsBackend.hpp"

namespace graphics {

    class BackendFactory {
    public:
        static IGraphicsBackend* createBackend();
    };

}

#endif