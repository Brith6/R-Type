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

# Client sources
file(GLOB CLIENT_SOURCES client/*.cpp)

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
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    sfml::sfml
    pthread
)

# ============================================
# Client Executable
# ============================================
add_executable(r-type_client
    ${CLIENT_SOURCES}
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
    pthread
)
