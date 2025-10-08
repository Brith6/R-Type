#include "../Components/Enemy.hpp"
#include <iostream>
#include <stdlib.h>

SpawnObject::SpawnObject(registry &r)
{}

std::vector<Info> SpawnObject::call_system(registry &r, float deltaTime)
{
    srand(time(NULL));
    int posy = rand() % 1080;
    int posx = 1920;
    registry::entity_t enemy = r.spawn_entity();
    std::vector<Info> infos;

    r.emplace_component<PositionComponent>(enemy, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)});
    r.emplace_component<DestroyableComponent>(enemy, DestroyableComponent{});
    r.emplace_component<ShootComponent>(enemy, ShootComponent{});
    r.emplace_component<ComputerComponent>(enemy, ComputerComponent{});
    r.emplace_component<TextureComponent>(enemy, TextureComponent{"path/to/texture.png"});
    r.emplace_component<LifeComponent>(enemy, LifeComponent{3});
    r.emplace_component<RectComponent>(enemy, RectComponent{0, 0, 50, 50});
    
    infos.push_back(Info{typeid(PositionComponent), enemy, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)}});
    infos.push_back(Info{typeid(PositionComponent), enemy, PositionComponent{static_cast<float>(posx), static_cast<float>(posy)}});
    infos.push_back(Info{typeid(DestroyableComponent), enemy, DestroyableComponent{}});
    infos.push_back(Info{typeid(ShootComponent), enemy, ShootComponent{}});
    infos.push_back(Info{typeid(ComputerComponent), enemy, ComputerComponent{}});
    infos.push_back(Info{typeid(TextureComponent), enemy, TextureComponent{"path/to/texture.png"}});
    infos.push_back(Info{typeid(LifeComponent), enemy, LifeComponent{3}});
    infos.push_back(Info{typeid(RectComponent), enemy, RectComponent{0, 0, 50, 50}});
    return infos;
}
