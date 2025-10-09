/*
** EPITECH PROJECT, 2025
** NANOTEKSPICE
** File description:
** signal.cpp
*/

#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include "Signal.hpp"

volatile sig_atomic_t lp = 0;

void breakLoop(int signal)
{
    if (signal == SIGINT)
        lp = 1;
    return;
}

void SIGNAL::SIGNAL_LOOP::set_SIGINIT_action()
{
    struct sigaction act;
    bzero(&act, sizeof(act));
    act.sa_handler = &breakLoop;
    sigaction(SIGINT, &act, NULL);
    return;
}

SIGNAL::SIGNAL_LOOP::~SIGNAL_LOOP()
{
}
