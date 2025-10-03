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
    
    // Charge un plugin et l'enregistre dans le registre
    void loadPlugin(const std::string &path, registry &r);
    
    // Retourne le handle d'un plugin chargé (pour récupérer d'autres symboles)
    void* getHandle(const std::string &path) const;
    
    // Charge un plugin sans l'enregistrer (utile pour les backends)
    void* loadLibrary(const std::string &path);
    
    // Ferme manuellement un handle
    void closeHandle(void* handle);
    
private:
    std::vector<void*> _handles;
    std::unordered_map<std::string, void*> _pathToHandle;
};

#endif /* !SYSTEMLOADER_HPP_ */