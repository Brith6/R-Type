#include "SparseArrayImpl.hpp"
#include "../Graphic/Components/hpp/Transform.hpp"
#include "../Graphic/Components/hpp/Drawable.hpp"
#include "../Graphic/Components/hpp/Controllable.hpp"
#include "../Graphic/Components/hpp/Camera.hpp"
#include "../Graphic/Components/hpp/Audio.hpp"
#include "../Graphic/Components/hpp/Text.hpp"
#include "../Graphic/Components/hpp/UIElement.hpp"

// Physics Components
#include "../Physics/Components/Physics.hpp"
#include "../Physics/Components/Movement.hpp"
#include "../Physics/Components/Enemy.hpp"
#include "../Physics/Components/Shooter.hpp"
#include "../Physics/Components/Collider.hpp"

// Graphic Components
template class sparse_array<component::transform>;
template class sparse_array<component::Drawable>;
template class sparse_array<component::controllable>;
template class sparse_array<component::Camera>;
// Physics Components - Movement & Position
template class sparse_array<PositionComponent>;
template class sparse_array<VelocityComponent>;
template class sparse_array<GravityComponent>;
template class sparse_array<AccelerationComponent>;
template class sparse_array<RigidbodyComponent>;
template class sparse_array<BoundaryComponent>;

// Physics Components - Game Entities
template class sparse_array<TextureComponent>;
template class sparse_array<RectComponent>;
template class sparse_array<LifeComponent>;
template class sparse_array<DestroyableComponent>;
template class sparse_array<ShootComponent>;
template class sparse_array<ComputerComponent>;

// Physics Components - Shooter System
template class sparse_array<FireComponent>;
template class sparse_array<MvtComponent>;

// Physics Components - Collision System
template class sparse_array<ColliderComponent>;
template class sparse_array<DamageComponent>;
template class sparse_array<HealthComponent>;

// Registry Method Instantiations for Physics Components
#include "RegistryImpl.hpp"

// Position & Movement Components
template sparse_array<PositionComponent>& registry::register_components<PositionComponent>();
template sparse_array<PositionComponent>& registry::get_components<PositionComponent>();

template sparse_array<VelocityComponent>& registry::register_components<VelocityComponent>();
template sparse_array<VelocityComponent>& registry::get_components<VelocityComponent>();

template sparse_array<GravityComponent>& registry::register_components<GravityComponent>();
template sparse_array<GravityComponent>& registry::get_components<GravityComponent>();

template sparse_array<AccelerationComponent>& registry::register_components<AccelerationComponent>();
template sparse_array<AccelerationComponent>& registry::get_components<AccelerationComponent>();

template sparse_array<RigidbodyComponent>& registry::register_components<RigidbodyComponent>();
template sparse_array<RigidbodyComponent>& registry::get_components<RigidbodyComponent>();

template sparse_array<BoundaryComponent>& registry::register_components<BoundaryComponent>();
template sparse_array<BoundaryComponent>& registry::get_components<BoundaryComponent>();

// Game Entity Components
template sparse_array<TextureComponent>& registry::register_components<TextureComponent>();
template sparse_array<TextureComponent>& registry::get_components<TextureComponent>();

template sparse_array<RectComponent>& registry::register_components<RectComponent>();
template sparse_array<RectComponent>& registry::get_components<RectComponent>();

template sparse_array<LifeComponent>& registry::register_components<LifeComponent>();
template sparse_array<LifeComponent>& registry::get_components<LifeComponent>();

template sparse_array<DestroyableComponent>& registry::register_components<DestroyableComponent>();
template sparse_array<DestroyableComponent>& registry::get_components<DestroyableComponent>();

template sparse_array<ShootComponent>& registry::register_components<ShootComponent>();
template sparse_array<ShootComponent>& registry::get_components<ShootComponent>();

template sparse_array<ComputerComponent>& registry::register_components<ComputerComponent>();
template sparse_array<ComputerComponent>& registry::get_components<ComputerComponent>();

// Shooter System Components
template sparse_array<FireComponent>& registry::register_components<FireComponent>();
template sparse_array<FireComponent>& registry::get_components<FireComponent>();

template sparse_array<MvtComponent>& registry::register_components<MvtComponent>();
template sparse_array<MvtComponent>& registry::get_components<MvtComponent>();

// Collision System Components
template sparse_array<ColliderComponent>& registry::register_components<ColliderComponent>();
template sparse_array<ColliderComponent>& registry::get_components<ColliderComponent>();

template sparse_array<DamageComponent>& registry::register_components<DamageComponent>();
template sparse_array<DamageComponent>& registry::get_components<DamageComponent>();

template sparse_array<HealthComponent>& registry::register_components<HealthComponent>();
template sparse_array<HealthComponent>& registry::get_components<HealthComponent>();
