#ifndef IINPUTBACKEND_HPP_
#define IINPUTBACKEND_HPP_

namespace input {
    enum class Key;
    enum class MouseButton;
}

namespace input {
    class IInputBackend {
    public:
        virtual ~IInputBackend() = default;
        
        virtual bool isKeyPressed(int keyCode) const = 0;
        virtual bool isMouseButtonPressed(int buttonCode) const = 0;
    };
}

#endif