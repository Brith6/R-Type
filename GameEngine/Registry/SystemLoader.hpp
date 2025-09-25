/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** SystemLoader
*/

#ifndef SYSTEMLOADER_HPP_
#define SYSTEMLOADER_HPP_
#include "../../Include/R-Type.hpp"

class SystemLoader {
    public:
        SystemLoader() = default;
        ~SystemLoader();
        void loadPlugin(const std::string symbol, const std::string &path, registry &r);
    private:
        std::vector<void *> _handles;
};

#endif /* !SYSTEMLOADER_HPP_ */
