/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** Registry
*/

#ifndef REGISTRY_HPP_
#define REGISTRY_HPP_
#include "../../Include/R-Type.hpp"
#include "SparseArray.hpp"

// Forward declaration to break circular dependency
template <typename Component> class sparse_array;
class Isparse_array;

class registry {
    public:
        using entity_t = std::size_t;
        registry() = default;
        ~registry() = default;
        template <typename Component> sparse_array<Component> &register_components();
        template <typename Component> sparse_array<Component> &get_components();
        template <typename Component> sparse_array<Component> const &get_components() const;
        entity_t spawn_entity();
        entity_t entity_from_index(std::size_t idx);
        void kill_entity(entity_t const &e);
        template <typename Component> typename sparse_array<Component>::reference_type emplace_component(entity_t const &to, Component &&c);
        template <typename Component, typename... Params> typename sparse_array<Component>::reference_type emplace_component(entity_t const &to, Params &&... p);
        template <typename Component> void remove_component(entity_t const &from);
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
        std::vector<std::function<void (registry &)>> _function_systems;
};
#include "SparseArray.hpp"
#endif /* !REGISTRY_HPP_ */