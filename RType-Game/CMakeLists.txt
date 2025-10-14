# ============================================
# RType-Game Library (Packets + States)
# ============================================

# Packets sources
file(GLOB PACKET_SOURCES Packets/*.cpp)

# States sources
file(GLOB STATE_SOURCES States/*.cpp)

# Créer une bibliothèque pour le jeu R-Type
add_library(rtype_game_lib STATIC
    ${PACKET_SOURCES}
    ${STATE_SOURCES}
)

target_include_directories(rtype_game_lib PUBLIC
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(rtype_game_lib PUBLIC
    game_engine
    sfml::sfml
)

set_target_properties(rtype_game_lib PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
