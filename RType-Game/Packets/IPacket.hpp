/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2
** File description:
** IPacket - Interface de base pour tous les packets réseau
*/

#ifndef IPACKET_HPP_
#define IPACKET_HPP_

#include <vector>
#include <cstdint>

/**
 * @brief Types de packets utilisés dans R-Type
 */
enum class PacketType : uint8_t {
    // Connexion
    LOGIN = 0x01,
    LOGIN_RESPONSE = 0x02,
    LOGOUT = 0x03,
    ROOMCONNECTION = 0x04,
    
    // Gameplay
    INPUT = 0x10,           // Inputs du joueur (clavier)
    GAME_STATE = 0x11,      // État complet du jeu (entités)
    SPAWN_ENTITY = 0x12,    // Spawn d'une entité
    DESTROY_ENTITY = 0x13,  // Destruction d'une entité
    UPDATE_ENTITY = 0x14,   // Mise à jour d'une entité
    START_GAME = 0x15,      // Signal pour démarrer le jeu (serveur -> tous les clients)
    READY = 0x16,           // Signal qu'un joueur est prêt (client -> serveur)
    
    // Méta
    PING = 0x20,
    PONG = 0x21,
    ACK = 0x22,             // Acknowledgment pour reliable delivery
    
    // Erreurs
    ERROR_PACKET = 0xFF,

    // Lobby
    LOBBY = 0x30
};

/**
 * @brief Interface de base pour tous les packets
 * 
 * Tous les packets doivent implémenter :
 * - getType() : Retourne le type du packet
 * - serialize() : Convertit le packet en bytes pour l'envoi
 * - deserialize() : Reconstruit le packet depuis des bytes
 */
class IPacket {
public:
    virtual ~IPacket() = default;
    
    /**
     * @brief Retourne le type du packet
     */
    virtual PacketType getType() const = 0;
    
    /**
     * @brief Sérialise le packet en bytes
     * @return Vector de bytes prêt à être envoyé sur le réseau
     */
    virtual std::vector<uint8_t> serialize() const = 0;
    
    /**
     * @brief Désérialise des bytes en packet
     * @param data Bytes reçus du réseau
     */
    virtual void deserialize(const std::vector<uint8_t> &data) = 0;
};

#endif /* !IPACKET_HPP_ */
