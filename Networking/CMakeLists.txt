# ============================================
# Networking Library (Common + Server + Client)
# ============================================

# Common networking sources
set(NETWORKING_COMMON_SOURCES
    PacketsManager.cpp
    Signal.cpp
    compress.cpp
    encrypt.cpp
)

# Server sources
file(GLOB SERVER_SOURCES server/*.cpp)

# Client library sources (without main files)
set(CLIENT_LIB_SOURCES
    client/ClientHub.cpp
    client/ClientRoom.cpp
    client/GameClient.cpp
)

# ============================================
# Server Executable
# ============================================
add_executable(r-type_server
    ${SERVER_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(r-type_server PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(r-type_server PRIVATE
    rtype_game_lib
    game_engine
    collision_system
    physics_system
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    sfml::sfml
    pthread
    ${CMAKE_DL_LIBS}
)

# ============================================
# Client Executables
# ============================================

# Main client (CLI version)
add_executable(r-type_client
    client/main.cpp
    ${CLIENT_LIB_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(r-type_client PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(r-type_client PRIVATE
    rtype_game_lib
    game_engine
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    sfml::sfml
    pthread
)

# Graphical client
add_executable(r-type_graphical_client
    client/main_graphical_client.cpp
    ${CLIENT_LIB_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(r-type_graphical_client PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(r-type_graphical_client PRIVATE
    rtype_game_lib
    game_engine
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    sfml::sfml
    pthread
)

# Lobby test client
add_executable(lobby_client_test
    client/main_lobby_test.cpp
    ${CLIENT_LIB_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(lobby_client_test PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(lobby_client_test PRIVATE
    rtype_game_lib
    game_engine
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    pthread
)

# Metrics demo client
add_executable(metrics_demo
    client/main_metrics_demo.cpp
    ${CLIENT_LIB_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(metrics_demo PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(metrics_demo PRIVATE
    rtype_game_lib
    game_engine
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    pthread
)
