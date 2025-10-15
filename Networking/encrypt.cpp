/*
** EPITECH PROJECT, 2025
** Rebirth [WSL: Ubuntu]
** File description:
** encrypt
*/

#include <vector>
#include <iostream>

std::vector<u_int8_t> xor_crypt(const std::vector<u_int8_t> &input, u_int8_t seed = 0xAA)
{
    std::vector<u_int8_t> encrypted = input;

    for (auto &byte : encrypted)
        byte ^= seed;
    return encrypted;
}
