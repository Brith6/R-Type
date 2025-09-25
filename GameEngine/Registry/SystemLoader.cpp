/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** SystemLoader
*/

#include "SystemLoader.hpp"

SystemLoader::~SystemLoader()
{
    //je pourrais avoir d'eventuels segfault si je ne gere pas bien la fermeture des descripteur de dlopen.

    // for (auto h : _handles)
    //     dlclose(h);
    return;
}

void SystemLoader::loadPlugin(const std::string symbol, const std::string &path, registry &r)
{
    void *handle = dlopen(path.c_str(), RTLD_NOW);

    if (!handle)
        throw std::runtime_error(dlerror());
    auto registry_system = (void(*)(registry &))dlsym(handle, symbol.c_str());
    if (!registry_system)
        throw std::runtime_error(dlerror());
    registry_system(r);
    _handles.push_back(handle);
    return;
}
