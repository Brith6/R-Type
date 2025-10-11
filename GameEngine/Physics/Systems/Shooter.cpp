#include "../Components/Shooter.hpp"

FireComponent::FireComponent(int const speed) : _speed(speed) {}
int FireComponent::getSpeed() const {return _speed;}
void FireComponent::setSpeed(int const speed) {_speed = speed;}
MvtComponent::MvtComponent(float const speed) : _speed(speed) {}
float MvtComponent::getSpeed() const {return _speed;}
void MvtComponent::setSpeed(float const speed) {_speed = speed;}

std::vector<std::vector<Info>> ShootSystem::callSystem(std::string const texturePath)
{
    std::vector<std::vector<Info>> infos;
    auto const &positions = _registry.get_components<PositionComponent>();
    auto const &rects = _registry.get_components<RectComponent>();
    auto const &mvmts = _registry.get_components<MvtComponent>();
    auto const &shoots = _registry.get_components<ShootComponent>();
    for (size_t i = 0; i < positions.size() && i < rects.size() && i < mvmts.size() && i < shoots.size(); i++) {
        if (positions.has(i) && rects.has(i) && mvmts.has(i) && shoots.has(i)) {
            auto &pos = positions[i];
            auto &rect = rects[i];
            auto &mvt = mvmts[i];
            auto entity = _registry.spawn_entity();

            _registry.emplace_component<PositionComponent>(entity, PositionComponent{pos.x + rect.getW(), pos.y + rect.getH() / 2});
            _registry.emplace_component<RectComponent>(entity, RectComponent{0, 0, 10, 5}); 
            _registry.emplace_component<ColliderComponent>(entity, ColliderComponent{10, 5});
            _registry.emplace_component<TextureComponent>(entity, TextureComponent{texturePath});
            _registry.emplace_component<DamageComponent>(entity, DamageComponent{1});
            _registry.emplace_component<LifeComponent>(entity, LifeComponent{1});
            _registry.emplace_component<DestroyableComponent>(entity, DestroyableComponent{});
            _registry.emplace_component<MvtComponent>(entity, MvtComponent{static_cast<float>(mvt.getSpeed() + 5)}); 
            _registry.emplace_component<FireComponent>(entity, FireComponent{static_cast<int>(mvt.getSpeed() + 5)});
            std::vector<Info> info = {
                Info(typeid(PositionComponent), entity, PositionComponent{pos.x + rect.getW(), pos.y + rect.getH() / 2}),
                Info(typeid(RectComponent), entity, RectComponent{0, 0, 10, 5}),
                Info(typeid(MvtComponent), entity, MvtComponent{static_cast<float>(mvt.getSpeed() + 5)}),
                Info(typeid(ColliderComponent), entity, ColliderComponent{10, 5}),
                Info(typeid(TextureComponent), entity, TextureComponent{texturePath}),
                Info(typeid(DamageComponent), entity, DamageComponent{1}),
                Info(typeid(LifeComponent), entity, LifeComponent{1}),
                Info(typeid(DestroyableComponent), entity, DestroyableComponent{}),
                Info(typeid(FireComponent), entity, FireComponent{static_cast<int>(mvt.getSpeed() + 5)})
            };
            infos.push_back(info);
        }
    }
    return infos;
}

extern "C" {
    void* create_shoot_system(void* registry_ptr) {
        auto* reg = static_cast<registry*>(registry_ptr);
        return new ShootSystem(*reg);
    }
    void destroy_shoot_system(void* system) {
        delete static_cast<ShootSystem*>(system);
    }
    std::vector<std::vector<Info>> shoot_system_update(void* system, std::string const texturePath) {
        auto* shoot_sys = static_cast<ShootSystem*>(system);
        return shoot_sys->callSystem(texturePath);
    }
    const char* get_plugin_name() {
        return "ShootSystem";
    }
}
