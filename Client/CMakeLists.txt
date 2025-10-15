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
