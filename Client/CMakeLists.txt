# ============================================
# Standalone Game Client
# ============================================

add_executable(rtype_game
    main_game.cpp
)

target_include_directories(rtype_game PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(rtype_game PRIVATE
    rtype_game_lib
    game_engine
    ${CMAKE_DL_LIBS}
)

if (EXISTS "${CMAKE_SOURCE_DIR}/Networking")
    # Add networking sources so the in-game menu can open the networked lobby
    set(NETWORKING_COMMON_SOURCES
        ${CMAKE_SOURCE_DIR}/Networking/PacketsManager.cpp
        ${CMAKE_SOURCE_DIR}/Networking/Signal.cpp
        ${CMAKE_SOURCE_DIR}/Networking/compress.cpp
        ${CMAKE_SOURCE_DIR}/Networking/encrypt.cpp
    )

    target_sources(rtype_game PRIVATE
        ${NETWORKING_COMMON_SOURCES}
        ${CMAKE_SOURCE_DIR}/Networking/client/ClientHub.cpp
        ${CMAKE_SOURCE_DIR}/Networking/client/ClientRoom.cpp
    )

    target_link_libraries(rtype_game PRIVATE
        Boost::system
        Boost::thread
        lz4::lz4
        ZLIB::ZLIB
        pthread
    )
endif()

# ============================================
# Networked Game Client (connects directly to UDP room)
# ============================================

# Define networking sources
set(NETWORKING_COMMON_SOURCES
    ${CMAKE_SOURCE_DIR}/Networking/PacketsManager.cpp
    ${CMAKE_SOURCE_DIR}/Networking/Signal.cpp
    ${CMAKE_SOURCE_DIR}/Networking/compress.cpp
    ${CMAKE_SOURCE_DIR}/Networking/encrypt.cpp
)

set(CLIENT_LIB_SOURCES
    ${CMAKE_SOURCE_DIR}/Networking/client/ClientRoom.cpp
)

add_executable(rtype_networked_game
    main_networked_game.cpp
    ${CLIENT_LIB_SOURCES}
    ${NETWORKING_COMMON_SOURCES}
)

target_include_directories(rtype_networked_game PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(rtype_networked_game PRIVATE
    rtype_game_lib
    game_engine
    Boost::system
    Boost::thread
    lz4::lz4
    ZLIB::ZLIB
    sfml::sfml
    pthread
)

set_target_properties(rtype_networked_game PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)

