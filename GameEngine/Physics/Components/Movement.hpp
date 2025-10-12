#pragma once
/**
 * @file Movement.hpp
 * @brief Définit les composants liés au mouvement des entités.
 * 
 * Ce fichier contient les définitions des composants nécessaires pour gérer le mouvement des entités dans le moteur de jeu.
 * Il inclut les composants pour la position, la vitesse, l'accélération, la rotation et la vitesse angulaire.
 */

/**
 * @struct PositionComponent
 * @brief Représente la position d'une entité.
 */
struct PositionComponent {
    float x;
    float y;
};

/**
 * @struct VelocityComponent
 * @brief Représente la vitesse d'une entité.
 */
struct VelocityComponent {
    float vx;
    float vy;
};

/**
 * @struct AccelerationComponent
 * @brief Représente l'accélération d'une entité.
 */
struct AccelerationComponent {
    float ax;
    float ay;
};

/**
 * @struct RotationComponent
 * @brief Stocke l'angle de rotation d'une entité en degrés.
 */
struct RotationComponent {
    float angle;
};

/**
 * @struct AngularVelocityComponent
 * @brief Représente la vitesse de rotation d'une entité (degrés par seconde).
 * Une valeur positive tourne dans le sens horaire, une valeur négative dans le sens anti-horaire.
 */
struct AngularVelocityComponent {
    float speed;
};