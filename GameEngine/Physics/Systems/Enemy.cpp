#include "../Components/Enemy.hpp"
#include <iostream>
#include <stdlib.h>

SpawnObject::SpawnObject(registry &r){}

std::vector<Info> SpawnObject::call_system(registry &r, std::string const texturePath)
{
    srand(time(NULL));
    int posy = rand() % 1080;
    int posx = 1920;
    registry::entity_t new_entity = r.spawn_entity();
    std::vector<Info> infos;

    r.emplace_component<PositionComponent>(new_entity, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)});
    r.emplace_component<DestroyableComponent>(new_entity, DestroyableComponent{});
    r.emplace_component<ShootComponent>(new_entity, ShootComponent{});
    r.emplace_component<ComputerComponent>(new_entity, ComputerComponent{});
    r.emplace_component<TextureComponent>(new_entity, TextureComponent{texturePath});
    r.emplace_component<LifeComponent>(new_entity, LifeComponent{3});
    r.emplace_component<RectComponent>(new_entity, RectComponent{0, 0, 50, 50});
    
    infos.push_back(Info{typeid(PositionComponent), new_entity, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)}});
    infos.push_back(Info{typeid(PositionComponent), new_entity, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)}});
    infos.push_back(Info{typeid(DestroyableComponent), new_entity, DestroyableComponent{}});
    infos.push_back(Info{typeid(ShootComponent), new_entity, ShootComponent{}});
    infos.push_back(Info{typeid(ComputerComponent), new_entity, ComputerComponent{}});
    infos.push_back(Info{typeid(TextureComponent), new_entity, TextureComponent{texturePath}});
    infos.push_back(Info{typeid(LifeComponent), new_entity, LifeComponent{3}});
    infos.push_back(Info{typeid(RectComponent), new_entity, RectComponent{0, 0, 50, 50}});
    return infos;
}

extern "C" {
    void* create_spawn_object(registry &r) {
        return new SpawnObject(r);
    }
    void destroy_spawn_object(void* system) {
        delete static_cast<SpawnObject*>(system);
    }
    std::vector<Info> spawn_object_update(void* system, registry &r, std::string const texturePath) {
        auto* spawn_sys = static_cast<SpawnObject*>(system);
        return spawn_sys->call_system(r, texturePath);
    }
}
