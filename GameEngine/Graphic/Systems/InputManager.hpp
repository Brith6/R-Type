/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Input Manager
*/

#ifndef INPUTMANAGER_HPP_
#define INPUTMANAGER_HPP_

#include "InputEnums.hpp"
#include "../back_lib/IInputBackend.hpp"
#include <map>
#include <string>
#include <vector>

namespace input {
    
    struct ActionBinding {
        std::vector<Key> keys;
        std::vector<MouseButton> mouseButtons;
    };
    
    class InputManager {
    public:
        static InputManager& getInstance();
        
        void setBackend(IInputBackend* backend);
        
        void createAction(const std::string& actionName);
        void bindKey(const std::string& actionName, Key key);
        void bindMouseButton(const std::string& actionName, MouseButton button);
        void unbindKey(const std::string& actionName, Key key);
        
        bool isActionPressed(const std::string& actionName) const;
        bool isActionJustPressed(const std::string& actionName) const;
        bool isActionJustReleased(const std::string& actionName) const;
        
        bool isKeyPressed(Key key) const;
        bool isKeyJustPressed(Key key) const;
        bool isKeyJustReleased(Key key) const;
        
        bool isMouseButtonPressed(MouseButton button) const;
        
        float getAxis(const std::string& axisName) const;
        void createAxis(const std::string& axisName, Key negative, Key positive);
        
        void update();
        
    private:
        InputManager();
        InputManager(const InputManager&) = delete;
        InputManager& operator=(const InputManager&) = delete;
        
        IInputBackend* _backend;
        std::map<std::string, ActionBinding> _actions;
        std::map<Key, bool> _keyStates;
        std::map<Key, bool> _previousKeyStates;
        std::map<MouseButton, bool> _mouseButtonStates;
        
        struct AxisBinding {
            Key negativeKey;
            Key positiveKey;
        };
        std::map<std::string, AxisBinding> _axes;
    };
    
}

#endif