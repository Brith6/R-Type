/*
** EPITECH PROJECT, 2025
** NANOTEKSPICE
** File description:
** Signal.hpp
*/

#ifndef __SIGNAL__
    #define __SIGNAL__
    #include <string.h>
    #include <iostream>
    #include <signal.h>

namespace SIGNAL {
    class SIGNAL_LOOP {
        public:
            SIGNAL_LOOP() = default;
            void set_SIGINIT_action();
            ~SIGNAL_LOOP();
        private:
    };
}
extern  volatile sig_atomic_t lp;

#endif /* !__SIGNAL__ */
