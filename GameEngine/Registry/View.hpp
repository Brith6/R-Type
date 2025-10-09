#pragma once

#include "Registry.hpp"

template <typename... Components>
class view {
    private:
        registry& _r;

    public:
        class iterator {
            private:
                registry& _r;
                registry::entity_t _idx; // L'index (entité) actuel de l'itérateur
                
                // Trouver la prochaine entité valide contenant tous les composants requis
                void find_next_valid() {
                    while (_idx < _r.get_components<typename std::tuple_element<0, std::tuple<Components...>>::type>().size()) {
                        if ((_r.get_components<Components>().has(_idx) && ...)) {
                            return;
                        }
                        _idx++;
                    }
                }

            public:
                iterator(registry& r, registry::entity_t idx) : _r(r), _idx(idx) {
                    find_next_valid();
                }
                iterator& operator++() {
                    _idx++;
                    find_next_valid();
                    return *this;
                }
                registry::entity_t operator*() const {
                    return _idx;
                }
                bool operator==(const iterator& other) const {
                    return _idx == other._idx;
                }
                bool operator!=(const iterator& other) const {
                    return _idx != other._idx;
                }
        };
        explicit view(registry& r) : _r(r) {}
        iterator begin() {
            return iterator(_r, 0);
        }
        iterator end() {
            return iterator(_r, _r.get_components<typename std::tuple_element<0, std::tuple<Components...>>::type>().size());
        }
};