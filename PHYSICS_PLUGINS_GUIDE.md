# Guide d'utilisation des plugins physiques R-Type

## 🎯 Plugins disponibles

Vous avez maintenant **3 plugins physiques** prêts à utiliser :

### 📦 LibEngine/Systems/physics_system.so
- **Fonction**: Gestion du mouvement et de la physique
- **Interface C**:
  ```c
  void* create_physics_system();
  void destroy_physics_system(void* system);
  void physics_system_update(void* system, void* registry, float deltaTime);
  ```

### 📦 LibEngine/Systems/destroy_system.so
- **Fonction**: Gestion du cycle de vie des entités
- **Interface C**:
  ```c
  void* create_destroy_system();
  void destroy_destroy_system(void* system);
  void destroy_system_update(void* system, void* registry, float deltaTime);
  ```

### 📦 LibEngine/Systems/shooter_system.so
- **Fonction**: Création de projectiles
- **Interface C**:
  ```c
  void* create_shoot_system(void* registry);
  void destroy_shoot_system(void* system);
  void shoot_system_update(void* system, void* params);
  ```

## 🔧 Compilation et tests

### Compiler tous les plugins
```bash
make physics_plugins
```

### Tester les plugins
```bash
make run_physics_plugins    # Test de chargement
make run_simple_plugins     # Démonstration simple
```

## 🚀 Intégration dans votre R-Type

### 1. Chargement d'un plugin
```cpp
#include <dlfcn.h>

// Charger le plugin
void* handle = dlopen("LibEngine/Systems/physics_system.so", RTLD_LAZY);

// Obtenir les fonctions
auto create_func = (void* (*)()) dlsym(handle, "create_physics_system");
auto destroy_func = (void (*)(void*)) dlsym(handle, "destroy_physics_system");
auto update_func = (void (*)(void*, void*, float)) dlsym(handle, "physics_system_update");

// Créer le système
void* physics_system = create_func();
```

### 2. Utilisation dans la boucle de jeu
```cpp
// Dans votre boucle de jeu
float deltaTime = 0.016f; // 60 FPS

// Mettre à jour les systèmes physiques
update_func(physics_system, &registry, deltaTime);
```

### 3. Nettoyage
```cpp
// Détruire le système
destroy_func(physics_system);

// Décharger le plugin
dlclose(handle);
```

## 📋 Architecture recommandée

### Manager de plugins
```cpp
class PhysicsPluginManager {
    std::vector<PluginInfo> plugins;
public:
    bool loadPlugin(const std::string& path);
    void updateAll(registry& reg, float deltaTime);
    void cleanup();
};
```

### Utilisation dans le jeu principal
```cpp
int main() {
    registry gameRegistry;
    PhysicsPluginManager physicsManager;
    
    // Charger les plugins
    physicsManager.loadPlugin("LibEngine/Systems/physics_system.so");
    physicsManager.loadPlugin("LibEngine/Systems/destroy_system.so");
    physicsManager.loadPlugin("LibEngine/Systems/shooter_system.so");
    
    // Boucle de jeu
    while (gameRunning) {
        float deltaTime = calculateDeltaTime();
        
        // Mettre à jour la physique
        physicsManager.updateAll(gameRegistry, deltaTime);
        
        // Autres mises à jour (rendu, input, etc.)
    }
    
    return 0;
}
```

## ✅ Avantages de cette architecture

1. **Modularité**: Chaque système est un plugin indépendant
2. **Réutilisabilité**: Plugins utilisables dans d'autres projets
3. **Performance**: Compilation optimisée pour chaque système
4. **Maintenance**: Modifications indépendantes de chaque système
5. **Distribution**: Facile de distribuer/partager les plugins

## 🎮 Prêt pour R-Type !

Vos systèmes physiques sont maintenant packagés en plugins .so prêts à être intégrés dans votre jeu R-Type. Ils offrent toutes les fonctionnalités nécessaires pour la physique du jeu (mouvement, destruction, tir) dans une architecture modulaire et performante.
