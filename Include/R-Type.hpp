/*
** EPITECH PROJECT, 2025
** G-CPP-500-COT-5-1-rtype-2 [WSL: Ubuntu]
** File description:
** R-Type
*/

#ifndef R_TYPE_HPP_
#define R_TYPE_HPP_
#include <iostream>
#include <typeindex>
#include <iostream>
#include <vector>
#include <algorithm>
#include <optional>
#include <deque>
#include <map>
#include <functional>
#include <memory>
#include <unordered_map>
#include <functional>
#include <SFML/Graphics.hpp>
#include <dlfcn.h>
#include <boost/asio.hpp>
#include <boost/thread/thread_pool.hpp>
#include <boost/lockfree/queue.hpp>
#include <mutex>
#include <memory>
#include <queue>
#include <zlib.h>
#include <lz4frame.h>
#include <unordered_map>

enum state {
    normal = 0,
    banned = 1,
    suspended = 2
};
struct AuthToken {
    uint64_t user_id;
    uint64_t timestamp;
    uint32_t session_id;
    char signature[32];
};

struct client {
    std::string name;
    std::string password;
    bool have_tokens;
    AuthToken tokens;
    state s;
};

namespace communication {
    enum typePacket {
        authentification,
        loginServerHub,
        logoutServerHub,
        loginGame,
        logoutGame,
        tokens,
        syncServerGame
    };
    struct FPacket {
        typePacket type;
    };
}


// #include "../GameEngine/Registry/SparseArray.hpp"
// #include "../GameEngine/Registry/Registry.hpp"
// #include "../GameEngine/Registry/SystemLoader.hpp"
std::vector<u_int8_t> xor_crypt(const std::vector<u_int8_t> &input, u_int8_t seed = 0xAA);
std::vector<u_int8_t> compress_lz4(const std::vector<u_int8_t> &input);
std::vector<u_int8_t> decompress_lz4(const std::vector<u_int8_t> &input);
#endif /* !R_TYPE_HPP_ */
