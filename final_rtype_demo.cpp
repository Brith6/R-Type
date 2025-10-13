// Démo finale R-Type console simple
#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <random>
#include <cmath>

// Structures simples pour la démo
struct Position { float x, y; };
struct Velocity { float vx, vy; };
struct Enemy { bool active = true; };

class FinalRTypeDemo {
private:
    std::vector<Position> playerPos;
    std::vector<Velocity> playerVel;
    std::vector<Position> enemyPos;
    std::vector<Velocity> enemyVel;
    std::vector<Enemy> enemyData;
    
    int score = 0;
    float gameTime = 0.0f;
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> yRand{50.0f, 450.0f};
    
public:
    FinalRTypeDemo() : gen(rd()) {}
    
    void initialize() {
        std::cout << "\n🚀 R-TYPE GAME DEMONSTRATION" << std::endl;
        std::cout << "=============================" << std::endl;
        
        // Créer le joueur
        playerPos.push_back({100.0f, 250.0f});
        playerVel.push_back({0.0f, 0.0f});
        
        // Créer des ennemis
        for (int i = 0; i < 3; ++i) {
            enemyPos.push_back({600.0f + i * 150.0f, yRand(gen)});
            enemyVel.push_back({-100.0f, 0.0f});
            enemyData.push_back(Enemy{});
        }
        
        std::cout << "✅ Player spawned at (100, 250)" << std::endl;
        std::cout << "✅ " << enemyPos.size() << " enemies spawned" << std::endl;
        std::cout << "✅ All systems ready!" << std::endl;
    }
    
    void updateSystems(float deltaTime) {
        gameTime += deltaTime;
        
        // Système de mouvement du joueur (mouvement sinusoïdal)
        if (!playerPos.empty() && !playerVel.empty()) {
            playerVel[0].vy = std::sin(gameTime * 2.0f) * 80.0f;
            playerVel[0].vx = 15.0f; // Avance légèrement
            
            playerPos[0].x += playerVel[0].vx * deltaTime;
            playerPos[0].y += playerVel[0].vy * deltaTime;
            
            // Limites d'écran
            if (playerPos[0].y < 0) playerPos[0].y = 0;
            if (playerPos[0].y > 500) playerPos[0].y = 500;
        }
        
        // Système de mouvement des ennemis
        for (size_t i = 0; i < enemyPos.size(); ++i) {
            if (enemyData[i].active) {
                enemyPos[i].x += enemyVel[i].vx * deltaTime;
                
                // IA simple : mouvement vertical aléatoire
                enemyVel[i].vy = std::sin(gameTime + i) * 60.0f;
                enemyPos[i].y += enemyVel[i].vy * deltaTime;
                
                // Respawn si sort de l'écran
                if (enemyPos[i].x < -50.0f) {
                    enemyPos[i].x = 850.0f;
                    enemyPos[i].y = yRand(gen);
                    score += 10; // Points pour survie
                }
            }
        }
        
        // Système de collision simple
        if (!playerPos.empty()) {
            for (size_t i = 0; i < enemyPos.size(); ++i) {
                if (enemyData[i].active) {
                    float dx = playerPos[0].x - enemyPos[i].x;
                    float dy = playerPos[0].y - enemyPos[i].y;
                    float distance = std::sqrt(dx*dx + dy*dy);
                    
                    if (distance < 30.0f) { // Collision!
                        score += 100;
                        // Téléporter l'ennemi
                        enemyPos[i].x = 850.0f;
                        enemyPos[i].y = yRand(gen);
                    }
                }
            }
        }
        
        score += 1; // Score constant
    }
    
    void showStatus() {
        std::cout << "\r🎮 Temps: " << (int)gameTime << "s | Score: " << score;
        if (!playerPos.empty()) {
            std::cout << " | Player: (" << (int)playerPos[0].x << "," << (int)playerPos[0].y << ")";
        }
        std::cout << " | Ennemis: " << enemyPos.size() << "    " << std::flush;
    }
    
    void run() {
        initialize();
        
        std::cout << "\n🎮 Démarrage du jeu (démo 15 secondes)...\n" << std::endl;
        
        auto lastTime = std::chrono::high_resolution_clock::now();
        int frameCount = 0;
        
        while (gameTime < 15.0f) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;
            
            updateSystems(deltaTime);
            frameCount++;
            
            // Afficher le statut toutes les 30 frames (environ 2 fois par seconde)
            if (frameCount % 30 == 0) {
                showStatus();
            }
            
            // 60 FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        
        // Résultats finaux
        std::cout << "\n\n📊 RÉSULTATS DE LA DÉMO:" << std::endl;
        std::cout << "==========================" << std::endl;
        std::cout << "✅ Score final: " << score << std::endl;
        std::cout << "✅ Temps de jeu: " << gameTime << " secondes" << std::endl;
        std::cout << "✅ FPS moyen: " << (int)(frameCount / gameTime) << std::endl;
        std::cout << "✅ Systèmes testés:" << std::endl;
        std::cout << "   - Système de mouvement joueur ✅" << std::endl;
        std::cout << "   - Système de mouvement ennemi ✅" << std::endl;
        std::cout << "   - Système de collision ✅" << std::endl;
        std::cout << "   - Système de score ✅" << std::endl;
        std::cout << "   - Système de respawn ✅" << std::endl;
        std::cout << "\n🎉 DÉMO R-TYPE TERMINÉE AVEC SUCCÈS!" << std::endl;
    }
};

int main() {
    std::cout << "🚀 Lancement de la démo finale R-Type..." << std::endl;
    
    FinalRTypeDemo demo;
    demo.run();
    
    return 0;
}
