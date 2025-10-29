cmake_minimum_required(VERSION 3.16)
project(RType VERSION 1.0.0 LANGUAGES CXX)

# ============================================
# Configuration générale
# ============================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Options du projet
option(BUILD_TESTS "Build the tests" OFF)
option(BUILD_PLUGINS "Build the game engine plugins" ON)

# ============================================
# Dépendances Conan
# ============================================
list(APPEND CMAKE_PREFIX_PATH ${CMAKE_BINARY_DIR})
list(APPEND CMAKE_PREFIX_PATH ${CMAKE_BINARY_DIR}/build/Release/generators)
list(APPEND CMAKE_MODULE_PATH ${CMAKE_BINARY_DIR})
list(APPEND CMAKE_MODULE_PATH ${CMAKE_BINARY_DIR}/build/Release/generators)

find_package(Boost REQUIRED COMPONENTS system thread)
find_package(SFML REQUIRED COMPONENTS graphics window system)
find_package(lz4 REQUIRED)
find_package(ZLIB REQUIRED)

# Pour les plugins .so
set(CMAKE_INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

# ============================================
# Binaires à la racine du repo
# ============================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/LibEngine)

# ============================================
# Sous-projets
# ============================================
add_subdirectory(GameEngine)
add_subdirectory(RType-Game)
add_subdirectory(Networking)
add_subdirectory(Client)

# ============================================
# Plugins (si activés)
# ============================================
if(BUILD_PLUGINS)
    add_subdirectory(LibEngine)
endif()

# ============================================
# Installation
# ============================================
install(TARGETS r-type_server r-type_client rtype_game
    RUNTIME DESTINATION bin
)

if(BUILD_PLUGINS)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/LibEngine/
        DESTINATION lib/LibEngine
        FILES_MATCHING PATTERN "*.so"
    )
endif()

# ============================================
# Documentation
# ============================================
# ============================================
# Cible de nettoyage (fclean)
# ============================================
add_custom_target(fclean
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_SOURCE_DIR}/r-type_server
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_SOURCE_DIR}/r-type_client
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_SOURCE_DIR}/rtype_game
    COMMAND find ${CMAKE_SOURCE_DIR}/LibEngine -type f -name "*.so" -delete 2>/dev/null || true
    COMMENT "Cleaning all build artifacts and binaries..."
)

# ============================================
# Cible re (fclean + rebuild)
# ============================================
add_custom_target(re
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target fclean
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} -j
    COMMENT "Rebuilding from scratch..."
    VERBATIM
)

# ============================================
# Documentation
# ============================================
message(STATUS "========================================")
message(STATUS "R-Type Project Configuration")
message(STATUS "========================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build tests: ${BUILD_TESTS}")
message(STATUS "Build plugins: ${BUILD_PLUGINS}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "========================================")
