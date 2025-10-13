#pragma once

#include "Registry.hpp"

/**
 * @class view
 * @brief Permet d'itérer sur les entités possédant un ensemble spécifique de composants.
 * 
 * La classe `view` fournit une interface pour parcourir les entités dans un registre qui possèdent tous les composants spécifiés.
 * Elle utilise des itérateurs pour permettre une itération facile et efficace.
 * 
 * @tparam Components Liste des types de composants à filtrer.
 */
template <typename... Components>
class view {
    private:
        registry& _r;

    public:
        /**
         * @class iterator
         * @brief Itérateur pour parcourir les entités dans la vue.
         * 
         * Cet itérateur parcourt les entités dans le registre et ne renvoie que celles qui possèdent tous les composants spécifiés.
         */
        class iterator {
            private:
                registry& _r;
                registry::entity_t _idx; // L'index (entité) actuel de l'itérateur

                /**
                 * @brief Trouve le prochain index valide qui possède tous les composants requis.
                 * 
                 * Cette méthode incrémente l'index jusqu'à ce qu'elle trouve une entité qui possède tous les composants spécifiés.
                 * Si aucun index valide n'est trouvé, l'index sera égal à la taille du tableau de composants.
                 */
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