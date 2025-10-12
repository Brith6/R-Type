#pragma once

/**
 * @file Physics.hpp
 * @brief Définit les composants liés à la physique des entités.
 * 
 * Ce fichier contient les définitions des composants nécessaires pour gérer la physique des entités dans le moteur de jeu.
 * Il inclut les composants pour la gravité, le corps rigide et les limites de l'espace de jeu.
 */

/**
 * @struct GravityComponent
 * @brief Représente une force de gravité appliquée à une entité.
 * 
 * Les forces fx et fy sont appliquées à la vélocité de l'entité à chaque mise à jour.
 */
struct GravityComponent {
    float fx;
    float fy;
};

/**
 * @enum PhysicsType
 * @brief Types de corps rigides pour les entités.
 * 
 * - STATIC : Ne bouge pas, affecte les autres mais n'est pas affecté.
 * - DYNAMIC : Bouge et est affecté par les forces.
 * - KINEMATIC : Bouge mais n'est pas affecté par les forces (utilisé pour des mouvements contrôlés).
 */
enum class PhysicsType {
    STATIC,
    DYNAMIC,
    KINEMATIC
};

/**
 * @struct RigidbodyComponent
 * @brief Définit le type de corps rigide d'une entité.
 */
struct RigidbodyComponent {
    PhysicsType type;
};

/**
 * @enum BoundaryBehavior
 * @brief Comportement lorsqu'une entité dépasse les limites définies.
 * 
 * - STOP : L'entité s'arrête aux limites.
 * - DESTROY : L'entité est supprimée lorsqu'elle dépasse les limites.
 * - BOUNCE : L'entité rebondit lorsqu'elle atteint les limites. (Non implémenté)
 * - WRAP : L'entité réapparaît de l'autre côté lorsqu'elle dépasse les limites. (Non implémenté)
 */
enum class BoundaryBehavior {
    STOP,
    DESTROY,
    // BOUNCE,
    // WRAP
};

/**
 * @struct BoundaryComponent
 * @brief Définit les limites de l'espace de jeu pour une entité.
 * 
 * Les limites sont définies par minX, maxX, minY et maxY.
 * Le comportement spécifie ce qui se passe lorsque l'entité dépasse ces limites.
 */
struct BoundaryComponent {
    float minX;
    float maxX;
    float minY;
    float maxY;
    BoundaryBehavior behavior;
};