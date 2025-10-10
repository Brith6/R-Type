/*
** EPITECH PROJECT, 2025
** Registry.cpp
*/

#include "Registry.hpp"
#include "SparseArray.hpp"
#include <iostream>
#include <stdexcept>

// =======================
// Gestion des entités
// =======================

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
    return static_cast<entity_t>(idx);
}

void registry::kill_entity(entity_t const &e)
{
    for (auto &function_delete : _erase_components)
        function_delete(*this, e);

    _free_ids.push_back(e);
}

// =======================
// Systèmes
// =======================

void registry::run_systems()
{
    for (auto &sys : _function_systems)
        sys(*this);
}
