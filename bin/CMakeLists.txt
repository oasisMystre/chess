find_package(SDL3 REQUIRED CONFIG)
find_package(SDL3_image REQUIRED CONFIG)

add_library(ChessLibrary)

target_sources(ChessLibrary
  PRIVATE
    src/sdl/sprite.cxx
    src/sdl/renderer.cxx

    src/ui/ui_manager.cxx
    src/ui/draw_piece.cxx

    src/board.cxx
    src/game.cxx 
    src/piece.cxx 
    src/square.cxx
   
   src/pieces/bishop.cxx 
   src/pieces/king.cxx 
   src/pieces/knight.cxx 
   src/pieces/pawn.cxx 
   src/pieces/queen.cxx 
   src/pieces/rook.cxx 
)

target_compile_definitions(ChessLibrary
  PRIVATE
    RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources"
)

target_include_directories(ChessLibrary
  PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(ChessLibrary
  PUBLIC
    SDL3::SDL3
    SDL3_image::SDL3_image
)
add_executable(chess)

target_sources(chess
  PRIVATE
    src/main.cpp
)

target_link_libraries(chess
  PRIVATE
    ChessLibrary
)
