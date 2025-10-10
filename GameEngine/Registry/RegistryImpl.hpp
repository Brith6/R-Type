// #ifndef REGISTRY_IMPL_HPP_
// #define REGISTRY_IMPL_HPP_

// #include "SparseArrayImpl.hpp"
// #include "Registry.hpp"
// #include <iostream>

// template <typename Component>
// inline sparse_array<Component> &registry::register_components()
// {
//     std::type_index index(typeid(Component));
//     if (_components_arrays.find(index) == _components_arrays.end()) {
//         _components_arrays[index] = std::make_unique<sparse_array<Component>>();
//         _erase_components.push_back(
//             [](registry &r, const registry::entity_t entity) {
//                 r.get_components<Component>().erase(entity);
//                 std::cout << "Delete a component of " << entity << std::endl;
//             }
//         );
//     }
//     return *static_cast<sparse_array<Component>*>(_components_arrays[index].get());
// }

// template <typename Component>
// inline sparse_array<Component> &registry::get_components()
// {
//     std::type_index index(typeid(Component));
//     if (_components_arrays.find(index) == _components_arrays.end())
//         throw std::runtime_error("Component is not registered.");
//     return *static_cast<sparse_array<Component>*>(_components_arrays[index].get());
// }

// template <typename Component>
// inline sparse_array<Component> const &registry::get_components() const
// {
//     std::type_index index(typeid(Component));
//     auto iterator = _components_arrays.find(index);
//     if (iterator == _components_arrays.end())
//         throw std::runtime_error("Component is not registered.");
//     return *static_cast<const sparse_array<Component>*>(iterator->second.get());
// }

// template <typename Component>
// inline typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Component &&c)
// {
//     auto &component = this->get_components<Component>();
//     return component.insert_at(to, std::forward<Component>(c));
// }

// template <typename Component, typename... Params>
// inline typename sparse_array<Component>::reference_type registry::emplace_component(entity_t const &to, Params &&...p)
// {
//     auto &component = this->get_components<Component>();
//     return component.emplace_at(to, std::forward<Params>(p)...);
// }

// template <typename Component>
// inline void registry::remove_component(entity_t const &from)
// {
//     this->get_components<Component>().erase(from);
// }

// #endif
