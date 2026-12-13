cmake_minimum_required(VERSION 3.20)

project(Game_Studio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The console application has ONE entry point: src/main.cpp.
# The old per-game main files are kept under examples/standalone and are not built here.
add_executable(Game_Studio
    src/main.cpp

    # Game implementations
    "src/Games/4x4Tic-Tac-Toe.cpp"
    "src/Games/Pyramid_TicTacToe.cpp"
    "src/Games/Memory-Game.cpp"
    "src/Games/_5x5TicTacToe.cpp"
    "src/Games/Word_TicTacToe.cpp"
)

target_include_directories(Game_Studio PRIVATE
    "${PROJECT_SOURCE_DIR}/include/FrameWork"
    "${PROJECT_SOURCE_DIR}/include/Games"
    "${PROJECT_SOURCE_DIR}/include/Menu"
)

# Keep the executable separate from the source tree.
set_target_properties(Game_Studio PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/App"
)

# Copy game assets next to the build output.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/Assets")
configure_file(
    "${PROJECT_SOURCE_DIR}/Assets/text/dic.txt"
    "${CMAKE_BINARY_DIR}/Assets/text/dic.txt"
    COPYONLY
)

# Optional: build the existing Windows GUI versions as separate applications.
# They each have their own WinMain, so they cannot be linked into Game_Studio.
option(BUILD_SEPARATE_WINDOWS_UIS "Build the separate Win32 game windows" OFF)

if(WIN32 AND BUILD_SEPARATE_WINDOWS_UIS)
    add_executable(Game_4x4_Windows WIN32
        "UI/4x4Tic-Tac-Toe-Windows.cpp"
        "src/Games/4x4Tic-Tac-Toe.cpp"
    )
    target_include_directories(Game_4x4_Windows PRIVATE
        "${PROJECT_SOURCE_DIR}/include/FrameWork"
        "${PROJECT_SOURCE_DIR}/include/Games"
        "${PROJECT_SOURCE_DIR}/include/Menu"
    )

    add_executable(Game_Memory_Windows WIN32
        "UI/Memory-Windows.cpp"
        "src/Games/Memory-Game.cpp"
    )
    target_include_directories(Game_Memory_Windows PRIVATE
        "${PROJECT_SOURCE_DIR}/include/FrameWork"
        "${PROJECT_SOURCE_DIR}/include/Games"
        "${PROJECT_SOURCE_DIR}/include/Menu"
    )

    add_executable(Game_Pyramid_Windows WIN32
        "UI/Pyramid-Windows.cpp"
        "src/Games/Pyramid_TicTacToe.cpp"
    )
    target_include_directories(Game_Pyramid_Windows PRIVATE
        "${PROJECT_SOURCE_DIR}/include/FrameWork"
        "${PROJECT_SOURCE_DIR}/include/Games"
        "${PROJECT_SOURCE_DIR}/include/Menu"
    )
endif()
