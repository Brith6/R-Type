/*
** EPITECH PROJECT, 2025
** Registry.hpp
** Header complet avec templates définies
*/

#ifndef REGISTRY_HPP_
#define REGISTRY_HPP_

#include "../../Include/R-Type.hpp"
#include "SparseArray.hpp"
#include <unordered_map>
#include <memory>
#include <typeindex>
#include <functional>
#include <vector>
#include <iostream>
#include <stdexcept>

// Forward declaration pour briser la dépendance circulaire
template <typename Component> class sparse_array;

class Isparse_array;

class registry {
public:
    using entity_t = std::size_t;

    registry() = default;
    ~registry() = default;

    // Templates pour composants
    template <typename Component>
    sparse_array<Component> &register_components();

    template <typename Component>
    sparse_array<Component> &get_components();

    template <typename Component>
    sparse_array<Component> const &get_components() const;

    entity_t spawn_entity();
    entity_t entity_from_index(std::size_t idx);
    void kill_entity(entity_t const &e);

    template <typename Component>
    typename sparse_array<Component>::reference_type emplace_component(entity_t const &to, Component &&c);

    template <typename Component, typename... Params>
    typename sparse_array<Component>::reference_type emplace_component(entity_t const &to, Params &&... p);

    template <typename Component>
    void remove_component(entity_t const &from);

    template<typename... Component, typename Function>
    void add_system(Function&& f) {
        _function_systems.push_back(std::forward<Function>(f));
    }

    template<typename... Component, typename Function>
    void add_system(Function const& f) {
        _function_systems.push_back(f);
    }

    void run_systems();

private:
    std::size_t _next_entity_id = 0;
    std::vector<entity_t> _free_ids;
    std::unordered_map<std::type_index, std::unique_ptr<Isparse_array>> _components_arrays;
    std::vector<std::function<void(registry &, entity_t const &)>> _erase_components;
    std::vector<std::function<void(registry &)>> _function_systems;
};

// =======================
// Définitions des templates
// =======================

template <typename Component>
sparse_array<Component> &registry::register_components()
{
    std::type_index index(typeid(Component));

    if (_components_arrays.find(index) == _components_arrays.end()) {
        _components_arrays[index] = std::make_unique<sparse_array<Component>>();
        _erase_components.push_back(
            [](registry &r, const registry::entity_t entity)
            {
                r.get_components<Component>().erase(entity);
                std::cout << "Delete a component of " << entity << std::endl;
            }
        );
    }
    return *static_cast<sparse_array<Component>*>(_components_arrays[index].get());
}

template <typename Component>
sparse_array<Component> &registry::get_components()
{
    std::type_index index(typeid(Component));
    auto it = _components_arrays.find(index);
    if (it == _components_arrays.end())
        throw std::runtime_error("Component is not registered.");
    return *static_cast<sparse_array<Component>*>(it->second.get());
}

template <typename Component>
sparse_array<Component> const &registry::get_components() const
{
    std::type_index index(typeid(Component));
    auto it = _components_arrays.find(index);
    if (it == _components_arrays.end())
        throw std::runtime_error("Component is not registered.");
    return *static_cast<const sparse_array<Component>*>(it->second.get());
}

template <typename Component>
typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Component &&c)
{
    return this->get_components<Component>().insert_at(to, c);
}

template <typename Component, typename... Params>
typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Params &&... p)
{
    return this->get_components<Component>().emplace_at(to, std::forward<Params>(p)...);
}

template <typename Component>
void registry::remove_component(entity_t const &from)
{
    this->get_components<Component>().erase(from);
}

#endif /* !REGISTRY_HPP_ */
