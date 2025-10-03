/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** Registry
*/

#include "Registry.hpp"
#include "SparseArray.hpp"

template <typename Component> sparse_array<Component> &registry::register_components()
{
    std::type_index index(typeid(Component));

    if (_components_arrays.find(index) == _components_arrays.end()) {
        _components_arrays[index] = std::make_unique<sparse_array<Component>>();
        _erase_components.push_back(
            [](registry &r, const registry::entity_t entity)
            {
                r.get_components<Component>().erase(entity);
                std::cout << "Delete a component of " << entity << std::endl;
                return;
            }
        );
    }
    return *static_cast<sparse_array<Component>*>(_components_arrays[index].get());
}

template <typename Component> sparse_array<Component> &registry::get_components()
{
    std::type_index index(typeid(Component));

    if (_components_arrays.find(index) == _components_arrays.end())
        throw std::runtime_error("Component is not registered.");
    return *static_cast<sparse_array<Component>*>(_components_arrays[index].get());
}


template <typename Component> sparse_array<Component> const &registry::get_components() const
{
    std::type_index index(typeid(Component));
    auto iterator = _components_arrays.find(index);


    if (iterator == _components_arrays.end())
        throw std::runtime_error("Component is not registered.");
    return *static_cast<const sparse_array<Component>*>(iterator->second.get());
}

registry::entity_t registry::spawn_entity()
{
    if (!_free_ids.empty()) {
        entity_t id = _free_ids.back();
        _free_ids.pop_back();
        return id;
    }
    return _next_entity_id++;
}

registry::entity_t registry::entity_from_index(std::size_t idx)
{
    // return entity_t(idx);
    return static_cast<entity_t>(idx);
}

void registry::kill_entity(entity_t const &e)
{
    for (auto &function_delete : _erase_components)
        function_delete(*this, e);
    _free_ids.push_back(e);
    return;
}

template <typename Component> typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Component &&c)
{
    auto component = this->get_components<Component>();
    return component.insert_at(to, c);
}

template <typename Component, typename... Params> typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Params &&...p)
{
    auto component = this->get_components<Component>();
    return component.emplace_at(to, std::forward<Params>(p)...);
}

template <typename Component> void registry::remove_component(entity_t const &from)
{
    this->get_components<Component>().erase(from);
    return;
}

// template<typename... Component, typename Function> void registry::add_system(Function &&f)
// {
//     _function_systems.push_back(std::forward<Function>(f));
//     return;
// }

// template<typename... Component, typename Function> void registry::add_system(Function const &f)
// {
//     _function_systems.push_back(std::forward<Function>(f));
//     return;
// }

void registry::run_systems()
{
    for (auto &sys : _function_systems)
        sys(*this);
    return;
}
