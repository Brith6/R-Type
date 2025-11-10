# ============================================
# GameEngine Library
# ============================================

# Registry sources
file(GLOB_RECURSE REGISTRY_SOURCES Registry/*.cpp)

# Input Manager sources
set(INPUT_MANAGER_SOURCES
    Graphic/Systems/InputMapper.cpp
    Graphic/Systems/InputManager.cpp
)

# Physics Systems sources (needed by server)
set(PHYSICS_SYSTEMS_SOURCES
    Physics/Systems/ShooterSystem.cpp
    Physics/Systems/CollisionSystem.cpp
)

# Créer une bibliothèque statique pour le moteur
add_library(game_engine STATIC
    ${REGISTRY_SOURCES}
    ${INPUT_MANAGER_SOURCES}
    ${PHYSICS_SYSTEMS_SOURCES}
)

target_include_directories(game_engine PUBLIC
    ${CMAKE_SOURCE_DIR}
)

target_link_libraries(game_engine PUBLIC
    ${CMAKE_DL_LIBS}
)

# Export pour utilisation par d'autres cibles
set_target_properties(game_engine PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
