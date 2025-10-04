/*
** EPITECH PROJECT, 2025
** R-Type Graphics
** File description:
** Input Enumerations
*/

#ifndef INPUT_ENUMS_HPP_
#define INPUT_ENUMS_HPP_

namespace input {
    
    enum class Key {
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        
        Num0, Num1, Num2, Num3, Num4,
        Num5, Num6, Num7, Num8, Num9,
        
        F1, F2, F3, F4, F5, F6,
        F7, F8, F9, F10, F11, F12,
        
        Left, Right, Up, Down,
        
        Numpad0, Numpad1, Numpad2, Numpad3, Numpad4,
        Numpad5, Numpad6, Numpad7, Numpad8, Numpad9,
        
        Escape, Space, Enter, Backspace, Tab,
        LControl, RControl, LShift, RShift,
        LAlt, RAlt, LSystem, RSystem,
        Menu, LBracket, RBracket,
        Semicolon, Comma, Period, Quote,
        Slash, Backslash, Tilde, Equal, Hyphen,
        
        Add, Subtract, Multiply, Divide,
        
        PageUp, PageDown, End, Home,
        Insert, Delete, Pause,
        
        Unknown
    };
    
    enum class MouseButton {
        Left,
        Right,
        Middle,
        XButton1,
        XButton2
    };
    
} // namespace input

#endif /* !INPUT_ENUMS_HPP_ */