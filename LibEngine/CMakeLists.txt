# ============================================
# Game Engine Plugins (.so)
# ============================================

# Créer les répertoires de sortie à la racine du projet
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Systems)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Backends)

# ============================================
# Render System Plugin
# ============================================
add_library(render_system MODULE
    ${CMAKE_SOURCE_DIR}/GameEngine/Graphic/Systems/Render_system.cpp
    ${CMAKE_SOURCE_DIR}/GameEngine/Registry/ComponentInstantiations.cpp
)

target_include_directories(render_system PRIVATE ${CMAKE_SOURCE_DIR})
set_target_properties(render_system PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Systems
)

# ============================================
# Input System Plugin
# ============================================
add_library(input_system MODULE
    ${CMAKE_SOURCE_DIR}/GameEngine/Graphic/Systems/Input_system.cpp
)

target_include_directories(input_system PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(input_system PRIVATE game_engine)
set_target_properties(input_system PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Systems
)

# ============================================
# SFML Backend Plugin
# ============================================
add_library(sfml_backend MODULE
    ${CMAKE_SOURCE_DIR}/GameEngine/Graphic/back_lib/SFMLBackend.cpp
)

target_include_directories(sfml_backend PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(sfml_backend PRIVATE
    sfml::sfml
)
set_target_properties(sfml_backend PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Backends
)

# ============================================
# Physics System Plugin
# ============================================
add_library(physics_system MODULE
    ${CMAKE_SOURCE_DIR}/GameEngine/Physics/Systems/PhysicsSystem.cpp
)

target_include_directories(physics_system PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(physics_system PRIVATE game_engine)
set_target_properties(physics_system PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Systems
)

# ============================================
# Collision System Plugin
# ============================================
add_library(collision_system MODULE
    ${CMAKE_SOURCE_DIR}/GameEngine/Physics/Systems/ColliderPhysic.cpp
)

target_include_directories(collision_system PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(collision_system PRIVATE game_engine)
set_target_properties(collision_system PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine/Systems
)

# ============================================
# Groupe de tous les plugins
# ============================================
add_custom_target(plugins ALL
    DEPENDS
        render_system
        input_system
        sfml_backend
        physics_system
        collision_system
)
