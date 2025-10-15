/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** SystemLoader
*/

#include "SystemLoader.hpp"

SystemLoader::~SystemLoader()
{
    for (auto h : _handles)
        dlclose(h);
}

void SystemLoader::loadPlugin(const std::string &path, registry &r)
{
    void *handle = dlopen(path.c_str(), RTLD_NOW);

    if (!handle)
        throw std::runtime_error(dlerror());
    auto registry_system = (void(*)(registry &))dlsym(handle, "register_systems");
    if (!registry_system)
        throw std::runtime_error(dlerror());
    registry_system(r);
    _handles.push_back(handle);
}
