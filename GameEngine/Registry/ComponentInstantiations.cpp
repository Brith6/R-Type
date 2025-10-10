#include "Registry.hpp"
#include "SparseArray.hpp"
#include "../Graphic/Components/hpp/Transform.hpp"
#include "../Graphic/Components/hpp/Drawable.hpp"
#include "../Graphic/Components/hpp/Text.hpp"
#include "../Graphic/Components/hpp/Camera.hpp"
#include "../Physics/Components/Movement.hpp"
#include "../Physics/Components/Collider.hpp"
#include "../Physics/Components/Physics.hpp"
#include "../../RType-Game/Components/Player.hpp"
#include "../../RType-Game/Components/Enemy.hpp"
#include "../../RType-Game/Components/Projectile.hpp"
#include "../../RType-Game/Components/Tag.hpp"

// Instanciation explicite des templates pour éviter les erreurs de linkage

// Composants graphiques
template class sparse_array<component::transform>;
template class sparse_array<component::Drawable>;
template class sparse_array<component::Text>;
template class sparse_array<component::Camera>;

// Composants de physique
template class sparse_array<PositionComponent>;
template class sparse_array<VelocityComponent>;
template class sparse_array<AccelerationComponent>;
template class sparse_array<GravityComponent>;
template class sparse_array<RigidbodyComponent>;
template class sparse_array<BoundaryComponent>;
template class sparse_array<ColliderComponent>;
template class sparse_array<HealthComponent>;
template class sparse_array<DamageComponent>;

// Composants de jeu
template class sparse_array<game::PlayerComponent>;
template class sparse_array<game::EnemyComponent>;
template class sparse_array<game::MovementPatternComponent>;
template class sparse_array<game::ProjectileComponent>;

// Tags
template class sparse_array<game::PlayerTag>;
template class sparse_array<game::EnemyTag>;
template class sparse_array<game::ProjectileTag>;
template class sparse_array<game::PowerUpTag>;
template class sparse_array<game::ObstacleTag>;
