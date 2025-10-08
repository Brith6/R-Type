#include "../Components/Enemy.hpp"
#include <iostream>
#include <stdlib.h>

SpawnEnemy::SpawnEnemy(registry &r)
{}

std::vector<Info> SpawnEnemy::call_system(registry &r, float deltaTime)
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
    
    infos.push_back(Info{typeid(PositionComponent), sizeof(PositionComponent), PositionComponent{static_cast<float>(posx), static_cast<float>(posy)}});
    infos.push_back(Info{typeid(DestroyableComponent), sizeof(DestroyableComponent), DestroyableComponent{}});
    infos.push_back(Info{typeid(ShootComponent), sizeof(ShootComponent), ShootComponent{}});
    infos.push_back(Info{typeid(ComputerComponent), sizeof(ComputerComponent), ComputerComponent{}});
    infos.push_back(Info{typeid(TextureComponent), sizeof(TextureComponent), TextureComponent{"path/to/texture.png"}});
    infos.push_back(Info{typeid(LifeComponent), sizeof(LifeComponent), LifeComponent{3}});
    infos.push_back(Info{typeid(RectComponent), sizeof(RectComponent), RectComponent{0, 0, 50, 50}});
    
    return infos;
}
