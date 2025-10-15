// Test minimal pour vérifier que vos systèmes se chargent
#include <dlfcn.h>
#include <iostream>

int main() {
    std::cout << "=== Test de chargement des systemes ===" << std::endl;
    
    // Test 1: Chargement du backend
    std::cout << "\n[1] Chargement du backend SFML..." << std::endl;
    void* backendHandle = dlopen("./LibEngine/Backends/sfml_backend.so", RTLD_NOW);
    if (!backendHandle) {
        std::cerr << "ERREUR: " << dlerror() << std::endl;
        return 1;
    }
    std::cout << "Backend charge avec succes!" << std::endl;
    
    // Test 2: Vérification de la fonction create_backend
    auto create_backend = dlsym(backendHandle, "create_backend");
    if (!create_backend) {
        std::cerr << "ERREUR: create_backend non trouve: " << dlerror() << std::endl;
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "create_backend trouve!" << std::endl;
    
    // Test 3: Chargement du système de rendu
    std::cout << "\n[2] Chargement du systeme de rendu..." << std::endl;
    void* renderHandle = dlopen("./LibEngine/Systems/render_system.so", RTLD_NOW);
    if (!renderHandle) {
        std::cerr << "ERREUR: " << dlerror() << std::endl;
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "Systeme de rendu charge avec succes!" << std::endl;
    
    // Test 4: Vérification des fonctions du render system
    auto set_backend = dlsym(renderHandle, "set_graphics_backend");
    if (!set_backend) {
        std::cerr << "ERREUR: set_graphics_backend non trouve: " << dlerror() << std::endl;
        dlclose(renderHandle);
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "set_graphics_backend trouve!" << std::endl;
    
    auto register_render = dlsym(renderHandle, "register_system");
    if (!register_render) {
        std::cerr << "ERREUR: register_system non trouve: " << dlerror() << std::endl;
        dlclose(renderHandle);
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "register_system trouve!" << std::endl;
    
    // Test 5: Chargement du système d'input
    std::cout << "\n[3] Chargement du systeme d'input..." << std::endl;
    void* inputHandle = dlopen("./LibEngine/Systems/input_system.so", RTLD_NOW);
    if (!inputHandle) {
        std::cerr << "ERREUR: " << dlerror() << std::endl;
        dlclose(renderHandle);
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "Systeme d'input charge avec succes!" << std::endl;
    
    // Test 6: Vérification de la fonction du input system
    auto register_input = dlsym(inputHandle, "register_system");
    if (!register_input) {
        std::cerr << "ERREUR: register_system non trouve: " << dlerror() << std::endl;
        dlclose(inputHandle);
        dlclose(renderHandle);
        dlclose(backendHandle);
        return 1;
    }
    std::cout << "register_system trouve!" << std::endl;
    
    // Nettoyage
    dlclose(inputHandle);
    dlclose(renderHandle);
    dlclose(backendHandle);
    
    std::cout << "\n=== TOUS LES TESTS REUSSIS! ===" << std::endl;
    std::cout << "Vos systemes sont correctement compiles et exportent les bonnes fonctions." << std::endl;
    
    return 0;
}