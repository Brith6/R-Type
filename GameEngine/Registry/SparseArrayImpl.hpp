/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** SparseArray Impl
*/

#ifndef SPARSEARRAY_IMPL_HPP_
#define SPARSEARRAY_IMPL_HPP_

#include "SparseArray.hpp"
#include <stdexcept>

template<typename Component>
typename sparse_array<Component>::reference_type sparse_array<Component>::operator[](size_t idx) {
    if (idx >= _data.size() || !_data[idx].has_value())
        throw std::out_of_range("idx invalid.");
    return *_data[idx];
}

template<typename Component>
typename sparse_array<Component>::const_reference_type sparse_array<Component>::operator[](size_t idx) const {
    if (idx >= _data.size() || !_data[idx].has_value())
        throw std::out_of_range("idx invalid.");
    return *_data[idx];
}

template<typename Component>
typename sparse_array<Component>::iterator sparse_array<Component>::begin() { return _data.begin(); }

template<typename Component>
typename sparse_array<Component>::const_iterator sparse_array<Component>::begin() const { return _data.begin(); }

template<typename Component>
typename sparse_array<Component>::const_iterator sparse_array<Component>::cbegin() const { return _data.cbegin(); }
template<typename Component>
typename sparse_array<Component>::iterator sparse_array<Component>::end() { return _data.end(); }

template<typename Component>
typename sparse_array<Component>::const_iterator sparse_array<Component>::end() const { return _data.end(); }

template<typename Component>
typename sparse_array<Component>::const_iterator sparse_array<Component>::cend() const { return _data.cend(); }

template<typename Component>
typename sparse_array<Component>::size_type sparse_array<Component>::size() const { return _data.size(); }

template<typename Component>
typename sparse_array<Component>::reference_type sparse_array<Component>::insert_at(size_type pos, Component const &value) {
    if (pos >= _data.size())
        _data.resize(pos + 1);
    _data[pos] = value;
    return *_data[pos];
}

template<typename Component>
typename sparse_array<Component>::reference_type sparse_array<Component>::insert_at(size_type pos, Component &&value) {
    if (pos >= _data.size())
        _data.resize(pos + 1);
    _data[pos] = std::move(value);
    return *_data[pos];
}

template<typename Component>
template<class... Params>
typename sparse_array<Component>::reference_type sparse_array<Component>::emplace_at(size_type pos, Params &&... args) {
    if (pos >= _data.size())
        _data.resize(pos + 1);
    _data[pos].emplace(std::forward<Params>(args)...);
    return *_data[pos];
}

template<typename Component>
void sparse_array<Component>::erase(size_type pos) {
    if (pos < _data.size())
        _data[pos].reset();
}

template<typename Component>
typename sparse_array<Component>::size_type sparse_array<Component>::get_index(value_type const &value) const {
    for (std::size_t x = 0; x < _data.size(); x++)
        if (_data[x] && std::addressof(*_data[x]) == std::addressof(value))
            return x;
    throw std::runtime_error("Component Not Found.");
}

template<typename Component>
bool sparse_array<Component>::has(size_type pos) const noexcept {
    return (pos < _data.size() && _data[pos].has_value());
}

template<typename Component>
typename sparse_array<Component>::value_type *sparse_array<Component>::get_ptr(size_type pos) {
    if (!has(pos))
        return nullptr;
    return &(*_data[pos]);
}

template<typename Component>
typename sparse_array<Component>::value_type *sparse_array<Component>::get_ptr(size_type pos) const {
    if (!has(pos))
        return nullptr;
    return const_cast<value_type*>(&(*_data[pos]));
}

#endif /* !SPARSEARRAY_IMPL_HPP_ */
