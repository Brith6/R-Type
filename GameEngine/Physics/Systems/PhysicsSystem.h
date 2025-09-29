#pragma once

class Registry;

#ifdef _WIN32
    #define SYSTEM_EXPORT __declspec(dllexport)
#else
    #define SYSTEM_EXPORT __attribute__((visibility("default")))
#endif

extern "C" {
    SYSTEM_EXPORT void *create_system();
    SYSTEM_EXPORT void destroy_system(void *system);
    SYSTEM_EXPORT void update_system(void *system, Registry &registry, float deltaTime);
}