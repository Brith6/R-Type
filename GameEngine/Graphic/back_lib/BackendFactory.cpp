#include "BackendFactory.hpp"

#ifdef USE_SFML_BACKEND
#include "SFMLBackend.hpp"
#endif

#ifdef USE_SDL_BACKEND
#include "SDLBackend.hpp"
#endif

namespace graphics {

IGraphicsBackend* BackendFactory::createBackend() {
#ifdef USE_SFML_BACKEND
    return new SFMLBackend();
#elif defined(USE_SDL_BACKEND)
    return new SDLBackend();
#else
    #error "No graphics backend selected! Use -DUSE_SFML_BACKEND or -DUSE_SDL_BACKEND"
#endif
}
}