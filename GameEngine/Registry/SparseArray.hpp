/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** SparseArray
*/

#ifndef SPARSEARRAY_HPP_
#define SPARSEARRAY_HPP_
#include "../../Include/R-Type.hpp"

class Isparse_array {
    public:
        virtual ~Isparse_array() = default;
};

template <typename Component> class sparse_array : public Isparse_array {
    public:
        using value_type = Component;
        using reference_type = value_type&;
        using const_reference_type = value_type const&;
        using container_t = std::vector<std::optional<value_type>>;
        using size_type = typename container_t::size_type;
        using iterator = typename container_t::iterator;
        using const_iterator = typename container_t::const_iterator;
    public:
        sparse_array() = default;
        sparse_array(sparse_array const &) = default;
        sparse_array(sparse_array &&) noexcept = default;
        ~sparse_array() = default;
        sparse_array &operator=(sparse_array const &) = default;
        sparse_array &operator=(sparse_array &&) noexcept = default;
        reference_type operator [](size_t idx);
        const_reference_type operator [](size_t idx) const;
        iterator begin();
        const_iterator begin() const;
        const_iterator cbegin() const;
        iterator end();
        const_iterator end() const;
        const_iterator cend() const;
        size_type size() const;
        reference_type insert_at(size_type pos, Component const &);
        reference_type insert_at(size_type pos, Component &&);
        template <class... Params> reference_type emplace_at(size_type pos, Params &&...);
        void erase(size_type pos);
        size_type get_index(value_type const &) const;
        bool has(size_type pos) const noexcept;
        value_type *get_ptr(size_type pos);
        value_type *get_ptr(size_type pos) const;
    private:
        container_t _data;
};

#endif /* !SPARSEARRAY_HPP_ */
