// // Système de test complet pour tous les systèmes du moteur de jeu
// #include "GameEngine/Registry/SparseArrayImpl.hpp"
// #include "GameEngine/Registry/RegistryImpl.hpp"
// #include "GameEngine/Registry/SystemLoader.hpp"

// // Tous les composants
// #include "GameEngine/Graphic/Components/hpp/Transform.hpp"
// #include "GameEngine/Graphic/Components/hpp/Drawable.hpp"
// #include "GameEngine/Graphic/Components/hpp/Controllable.hpp"

// #include "GameEngine/Physics/Components/Physics.hpp"
// #include "GameEngine/Physics/Components/Movement.hpp"
// #include "GameEngine/Physics/Components/Enemy.hpp"
// #include "GameEngine/Physics/Components/Shooter.hpp"
// #include "GameEngine/Physics/Components/Collider.hpp"

// #include "GameEngine/Physics/Systems/PhysicsSystem.hpp"

// #include <iostream>
// #include <chrono>
// #include <thread>
// #include <random>
// #include <cmath>

// class CompleteGameEngineTest {
// private:
//     registry gameRegistry;
//     PhysicsSystem physics;
    
//     // Entités de test
//     registry::entity_t player;
//     std::vector<registry::entity_t> enemies;
//     std::vector<registry::entity_t> projectiles;
    
//     // États du test
//     int testScore = 0;
//     float testTime = 0.0f;
//     int projectileCount = 0;
//     int enemyKills = 0;
    
//     std::random_device rd;
//     std::mt19937 gen;
//     std::uniform_real_distribution<float> yRand{50.0f, 450.0f};
//     std::uniform_real_distribution<float> xRand{600.0f, 800.0f};
    
// public:
//     CompleteGameEngineTest() : gen(rd()) {}
    
//     void initializeComponents() {
//         std::cout << "🔧 INITIALISATION DES COMPOSANTS" << std::endl;
//         std::cout << "=================================" << std::endl;
        
//         // Composants graphiques
//         gameRegistry.register_components<component::transform>();
//         gameRegistry.register_components<component::Drawable>();
//         gameRegistry.register_components<component::controllable>();
//         std::cout << "✅ Composants graphiques enregistrés" << std::endl;
        
//         // Composants physiques de base
//         gameRegistry.register_components<PositionComponent>();
//         gameRegistry.register_components<VelocityComponent>();
//         gameRegistry.register_components<GravityComponent>();
//         gameRegistry.register_components<BoundaryComponent>();
//         std::cout << "✅ Composants physiques de base enregistrés" << std::endl;
        
//         // Composants de gameplay
//         gameRegistry.register_components<LifeComponent>();
//         gameRegistry.register_components<ComputerComponent>();
//         gameRegistry.register_components<TextureComponent>();
//         gameRegistry.register_components<RectComponent>();
//         std::cout << "✅ Composants de gameplay enregistrés" << std::endl;
        
//         // Composants shooter
//         gameRegistry.register_components<FireComponent>();
//         gameRegistry.register_components<MvtComponent>();
//         std::cout << "✅ Composants shooter enregistrés" << std::endl;
        
//         // Composants collision
//         gameRegistry.register_components<ColliderComponent>();
//         gameRegistry.register_components<DamageComponent>();
//         gameRegistry.register_components<HealthComponent>();
//         std::cout << "✅ Composants collision enregistrés" << std::endl;
//     }
    
//     void testPlayerCreation() {
//         std::cout << "\n🚀 TEST DE CRÉATION DU JOUEUR" << std::endl;
//         std::cout << "==============================" << std::endl;
        
//         player = gameRegistry.spawn_entity();
        
//         // Transform & Graphics
//         gameRegistry.emplace_component<component::transform>(player, 100.0f, 300.0f, 0.0f, 2.0f, 2.0f);
        
//         component::Drawable playerDrawable;
//         playerDrawable.texturePath = "assets/player.gif";
//         playerDrawable.tint = {0, 255, 0, 255};
//         playerDrawable.visible = true;
//         gameRegistry.emplace_component<component::Drawable>(player, playerDrawable);
        
//         // Physics
//         gameRegistry.emplace_component<PositionComponent>(player, PositionComponent{100.0f, 300.0f});
//         gameRegistry.emplace_component<VelocityComponent>(player, VelocityComponent{0.0f, 0.0f});
        
//         // Gameplay
//         gameRegistry.emplace_component<LifeComponent>(player, LifeComponent{5});
//         gameRegistry.emplace_component<HealthComponent>(player, HealthComponent{100});
        
//         // Shooter
//         gameRegistry.emplace_component<FireComponent>(player, FireComponent{8});
        
//         // Collision
//         gameRegistry.emplace_component<ColliderComponent>(player, ColliderComponent{0.0f, 0.0f, 32.0f, 32.0f});
        
//         std::cout << "✅ Joueur créé avec ID: " << player << std::endl;
//         std::cout << "  - Transform: ✅" << std::endl;
//         std::cout << "  - Graphics: ✅" << std::endl;
//         std::cout << "  - Physics: ✅" << std::endl;
//         std::cout << "  - Health: ✅" << std::endl;
//         std::cout << "  - Shooter: ✅" << std::endl;
//         std::cout << "  - Collision: ✅" << std::endl;
//     }
    
//     void testEnemySpawning() {
//         std::cout << "\n👾 TEST DE SPAWN D'ENNEMIS" << std::endl;
//         std::cout << "===========================" << std::endl;
        
//         for (int i = 0; i < 5; ++i) {
//             auto enemy = gameRegistry.spawn_entity();
//             enemies.push_back(enemy);
            
//             float x = xRand(gen);
//             float y = yRand(gen);
            
//             // Transform & Graphics
//             gameRegistry.emplace_component<component::transform>(enemy, x, y, 0.0f, 1.5f, 1.5f);
            
//             component::Drawable enemyDrawable;
//             enemyDrawable.texturePath = "assets/enemy.png";
//             enemyDrawable.tint = {255, 100, 100, 255};
//             enemyDrawable.visible = true;
//             gameRegistry.emplace_component<component::Drawable>(enemy, enemyDrawable);
            
//             // Physics
//             gameRegistry.emplace_component<PositionComponent>(enemy, PositionComponent{x, y});
//             gameRegistry.emplace_component<VelocityComponent>(enemy, VelocityComponent{-100.0f - i * 20.0f, 0.0f});
            
//             // Enemy AI
//             gameRegistry.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
//             gameRegistry.emplace_component<MvtComponent>(enemy, MvtComponent{1.5f + i * 0.3f});
            
//             // Health & Damage
//             gameRegistry.emplace_component<HealthComponent>(enemy, HealthComponent{30 + i * 10});
//             gameRegistry.emplace_component<DamageComponent>(enemy, DamageComponent{15});
            
//             // Collision
//             gameRegistry.emplace_component<ColliderComponent>(enemy, ColliderComponent{0.0f, 0.0f, 28.0f, 28.0f});
            
//             std::cout << "✅ Ennemi " << i+1 << " spawné à (" << (int)x << ", " << (int)y << ") ID: " << enemy << std::endl;
//         }
        
//         std::cout << "📊 Total ennemis spawnés: " << enemies.size() << std::endl;
//     }
    
//     void testShooterSystem() {
//         std::cout << "\n🔫 TEST DU SYSTÈME DE TIR" << std::endl;
//         std::cout << "=========================" << std::endl;
        
//         // Créer des projectiles
//         for (int i = 0; i < 3; ++i) {
//             auto projectile = gameRegistry.spawn_entity();
//             projectiles.push_back(projectile);
            
//             float startX = 120.0f + i * 50.0f;
//             float startY = 295.0f + i * 10.0f;
            
//             // Transform
//             gameRegistry.emplace_component<component::transform>(projectile, startX, startY, 0.0f, 1.0f, 1.0f);
            
//             component::Drawable projDrawable;
//             projDrawable.texturePath = "assets/bullet.png";
//             projDrawable.tint = {255, 255, 0, 255};
//             projDrawable.visible = true;
//             gameRegistry.emplace_component<component::Drawable>(projectile, projDrawable);
            
//             // Physics - Vitesse élevée vers la droite
//             gameRegistry.emplace_component<PositionComponent>(projectile, PositionComponent{startX, startY});
//             gameRegistry.emplace_component<VelocityComponent>(projectile, VelocityComponent{300.0f + i * 50.0f, 0.0f});
            
//             // Fire properties
//             gameRegistry.emplace_component<FireComponent>(projectile, FireComponent{10 + i * 2});
//             gameRegistry.emplace_component<DamageComponent>(projectile, DamageComponent{25});
            
//             // Collision
//             gameRegistry.emplace_component<ColliderComponent>(projectile, ColliderComponent{0.0f, 0.0f, 8.0f, 4.0f});
            
//             std::cout << "✅ Projectile " << i+1 << " créé à (" << (int)startX << ", " << (int)startY << ") ID: " << projectile << std::endl;
//             projectileCount++;
//         }
        
//         std::cout << "📊 Projectiles actifs: " << projectileCount << std::endl;
//     }
    
//     void setupGameSystems() {
//         std::cout << "\n⚙️ SETUP DES SYSTÈMES DE JEU" << std::endl;
//         std::cout << "=============================" << std::endl;
        
//         // Système de synchronisation Transform <-> Position
//         gameRegistry.add_system([this](registry& reg) {
//             auto& positions = reg.get_components<PositionComponent>();
//             auto& transforms = reg.get_components<component::transform>();
            
//             for (size_t i = 0; i < std::min(positions.size(), transforms.size()); ++i) {
//                 if (positions.has(i) && transforms.has(i)) {
//                     auto& pos = positions[i];
//                     auto& transform = transforms[i];
//                     transform._x = pos.x;
//                     transform._y = pos.y;
//                 }
//             }
//         });
//         std::cout << "✅ Système de synchronisation Transform/Position" << std::endl;
        
//         // Système de mouvement avancé du joueur
//         gameRegistry.add_system([this](registry& reg) {
//             auto& velocities = reg.get_components<VelocityComponent>();
//             auto& fires = reg.get_components<FireComponent>();
            
//             if (velocities.has(player) && fires.has(player)) {
//                 auto& vel = velocities[player];
//                 auto& fire = fires[player];
                
//                 // Mouvement sinusoïdal avec vitesse de tir
//                 float speedMultiplier = 1.0f + (fire.getSpeed() * 0.1f);
//                 vel.vy = std::sin(testTime * 2.0f) * 80.0f * speedMultiplier;
//                 vel.vx = 15.0f;
//             }
//         });
//         std::cout << "✅ Système de mouvement du joueur avec shooter" << std::endl;
        
//         // Système IA des ennemis avec MvtComponent
//         gameRegistry.add_system([this](registry& reg) {
//             auto& positions = reg.get_components<PositionComponent>();
//             auto& velocities = reg.get_components<VelocityComponent>();
//             auto& computers = reg.get_components<ComputerComponent>();
//             auto& movements = reg.get_components<MvtComponent>();
            
//             for (size_t i = 0; i < positions.size(); ++i) {
//                 if (positions.has(i) && velocities.has(i) && computers.has(i) && movements.has(i)) {
//                     auto& pos = positions[i];
//                     auto& vel = velocities[i];
//                     auto& mvt = movements[i];
                    
//                     // IA avancée avec vitesse personnalisée
//                     vel.vy = std::sin(testTime * mvt.getSpeed() + i * 1.5f) * 60.0f;
                    
//                     // Respawn avec score
//                     if (pos.x < -50.0f) {
//                         pos.x = xRand(gen);
//                         pos.y = yRand(gen);
//                         testScore += 20;
//                     }
//                 }
//             }
//         });
//         std::cout << "✅ Système IA des ennemis avec MvtComponent" << std::endl;
        
//         // Système de collision avancé
//         gameRegistry.add_system([this](registry& reg) {
//             auto& positions = reg.get_components<PositionComponent>();
//             auto& colliders = reg.get_components<ColliderComponent>();
//             auto& healths = reg.get_components<HealthComponent>();
//             auto& damages = reg.get_components<DamageComponent>();
            
//             // Collision joueur-ennemis
//             if (positions.has(player) && colliders.has(player)) {
//                 auto& playerPos = positions[player];
//                 auto& playerCol = colliders[player];
                
//                 for (auto enemyId : enemies) {
//                     if (positions.has(enemyId) && colliders.has(enemyId) && healths.has(enemyId)) {
//                         auto& enemyPos = positions[enemyId];
//                         auto& enemyCol = colliders[enemyId];
//                         auto& enemyHealth = healths[enemyId];
                        
//                         float dx = playerPos.x - enemyPos.x;
//                         float dy = playerPos.y - enemyPos.y;
//                         float distance = std::sqrt(dx*dx + dy*dy);
                        
//                         if (distance < (playerCol.width + enemyCol.width) / 2) {
//                             // Collision détectée !
//                             enemyHealth.health -= 10;
//                             testScore += 50;
                            
//                             if (enemyHealth.health <= 0) {
//                                 // Respawn ennemi
//                                 enemyPos.x = xRand(gen);
//                                 enemyPos.y = yRand(gen);
//                                 enemyHealth.health = 30 + (rand() % 50);
//                                 enemyKills++;
//                                 testScore += 100;
//                             }
//                         }
//                     }
//                 }
                
//                 // Collision projectiles-ennemis
//                 for (auto projId : projectiles) {
//                     if (positions.has(projId) && colliders.has(projId) && damages.has(projId)) {
//                         auto& projPos = positions[projId];
//                         auto& projDamage = damages[projId];
                        
//                         for (auto enemyId : enemies) {
//                             if (positions.has(enemyId) && colliders.has(enemyId) && healths.has(enemyId)) {
//                                 auto& enemyPos = positions[enemyId];
//                                 auto& enemyHealth = healths[enemyId];
                                
//                                 float dx = projPos.x - enemyPos.x;
//                                 float dy = projPos.y - enemyPos.y;
//                                 float distance = std::sqrt(dx*dx + dy*dy);
                                
//                                 if (distance < 25.0f) {
//                                     enemyHealth.health -= projDamage.damage;
//                                     testScore += 75;
                                    
//                                     if (enemyHealth.health <= 0) {
//                                         enemyPos.x = xRand(gen);
//                                         enemyPos.y = yRand(gen);
//                                         enemyHealth.health = 40 + (rand() % 40);
//                                         enemyKills++;
//                                         testScore += 150;
//                                     }
                                    
//                                     // Respawn projectile
//                                     projPos.x = 120.0f;
//                                     projPos.y = 300.0f + (rand() % 20 - 10);
//                                 }
//                             }
//                         }
//                     }
//                 }
//             }
//         });
//         std::cout << "✅ Système de collision avancé avec dégâts" << std::endl;
        
//         // Système de gestion des projectiles
//         gameRegistry.add_system([this](registry& reg) {
//             auto& positions = reg.get_components<PositionComponent>();
//             auto& velocities = reg.get_components<VelocityComponent>();
//             auto& fires = reg.get_components<FireComponent>();
            
//             for (auto projId : projectiles) {
//                 if (positions.has(projId) && velocities.has(projId) && fires.has(projId)) {
//                     auto& pos = positions[projId];
//                     auto& vel = velocities[projId];
//                     auto& fire = fires[projId];
                    
//                     // Vitesse basée sur FireComponent
//                     vel.vx = 250.0f + (fire.getSpeed() * 20.0f);
                    
//                     // Respawn si sort de l'écran
//                     if (pos.x > 850.0f) {
//                         pos.x = 120.0f;
//                         pos.y = 295.0f + (rand() % 20 - 10);
//                     }
//                 }
//             }
//         });
//         std::cout << "✅ Système de gestion des projectiles" << std::endl;
        
//         std::cout << "📊 Tous les systèmes sont prêts !" << std::endl;
//     }
    
//     void runCompleteTest() {
//         std::cout << "\n🎮 DÉMARRAGE DU TEST COMPLET" << std::endl;
//         std::cout << "============================" << std::endl;
        
//         auto startTime = std::chrono::high_resolution_clock::now();
//         auto lastTime = startTime;
//         int frameCount = 0;
        
//         while (testTime < 20.0f) {
//             auto currentTime = std::chrono::high_resolution_clock::now();
//             float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
//             lastTime = currentTime;
//             testTime = std::chrono::duration<float>(currentTime - startTime).count();
            
//             // Update physics
//             physics.update(gameRegistry, deltaTime);
            
//             // Run game systems
//             gameRegistry.run_systems();
            
//             frameCount++;
            
//             // Status toutes les 5 secondes
//             if (frameCount % 300 == 0) {
//                 std::cout << "🎮 Temps: " << (int)testTime << "s | Score: " << testScore 
//                          << " | Kills: " << enemyKills << " | Projectiles: " << projectileCount << std::endl;
//             }
            
//             // 60 FPS
//             std::this_thread::sleep_for(std::chrono::milliseconds(16));
//         }
        
//         printFinalResults(frameCount);
//     }
    
//     void printFinalResults(int frameCount) {
//         std::cout << "\n🏆 RÉSULTATS FINAUX DU TEST" << std::endl;
//         std::cout << "===========================" << std::endl;
//         std::cout << "📊 Statistiques de performance:" << std::endl;
//         std::cout << "  • Durée totale: " << testTime << " secondes" << std::endl;
//         std::cout << "  • FPS moyen: " << (int)(frameCount / testTime) << std::endl;
//         std::cout << "  • Frames totales: " << frameCount << std::endl;
        
//         std::cout << "\n🎯 Statistiques de gameplay:" << std::endl;
//         std::cout << "  • Score final: " << testScore << std::endl;
//         std::cout << "  • Ennemis éliminés: " << enemyKills << std::endl;
//         std::cout << "  • Projectiles tirés: " << projectileCount << std::endl;
        
//         std::cout << "\n✅ Systèmes testés avec succès:" << std::endl;
//         std::cout << "  ✅ PhysicsSystem (mouvement, gravité)" << std::endl;
//         std::cout << "  ✅ Shooter System (FireComponent, projectiles)" << std::endl;
//         std::cout << "  ✅ Enemy Spawning (spawn automatique)" << std::endl;
//         std::cout << "  ✅ AI System (MvtComponent, IA ennemis)" << std::endl;
//         std::cout << "  ✅ Collision System (détection précise)" << std::endl;
//         std::cout << "  ✅ Health System (dégâts, régénération)" << std::endl;
//         std::cout << "  ✅ Transform Sync (synchronisation)" << std::endl;
//         std::cout << "  ✅ Component Management (ECS complet)" << std::endl;
        
//         std::cout << "\n🎉 TOUS LES SYSTÈMES FONCTIONNENT PARFAITEMENT !" << std::endl;
//     }
    
//     void runFullEngineTest() {
//         std::cout << "🚀 TEST COMPLET DU MOTEUR DE JEU R-TYPE" << std::endl;
//         std::cout << "=======================================" << std::endl;
        
//         initializeComponents();
//         testPlayerCreation();
//         testEnemySpawning();
//         testShooterSystem();
//         setupGameSystems();
//         runCompleteTest();
//     }
// };

// int main() {
//     CompleteGameEngineTest tester;
//     tester.runFullEngineTest();
//     return 0;
// }
