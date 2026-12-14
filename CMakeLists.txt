cmake_minimum_required(VERSION 3.20)

project(Game_Studio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The AI players search a lot: default to an optimized build.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Folder name must match the real folder (include/FrameWork) - Linux/macOS are case-sensitive.
set(GAME_INCLUDE_DIRS
    "${PROJECT_SOURCE_DIR}/include/FrameWork"
    "${PROJECT_SOURCE_DIR}/include/Games"
    "${PROJECT_SOURCE_DIR}/include/Menu"
)

set(GAME_SOURCES
    "src/Games/4x4Tic-Tac-Toe.cpp"
    "src/Games/Pyramid_TicTacToe.cpp"
    "src/Games/Memory-Game.cpp"
    "src/Games/_5x5TicTacToe.cpp"
    "src/Games/Word_TicTacToe.cpp"
    "src/Games/Numerical_Game.cpp"
    "src/Games/Vanishing_Game.cpp"
    "src/Games/SUS_Game.cpp"
    "src/Games/FourInRow_Game.cpp"
    "src/Games/Misere_Game.cpp"
    "src/Games/Dimond.cpp"
)

# ---------------------------------------------------------------
# 1) Console application (all platforms): src/main.cpp
# ---------------------------------------------------------------
add_executable(Game_Studio
    src/main.cpp
    ${GAME_SOURCES}
)
target_include_directories(Game_Studio PRIVATE ${GAME_INCLUDE_DIRS})
set_target_properties(Game_Studio PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/App"
)

# ---------------------------------------------------------------
# 2) NEXO: one Windows application that opens every game window
#    from a single launcher (UI/Nexo-Windows.cpp has the only WinMain).
# ---------------------------------------------------------------
option(BUILD_NEXO_GUI "Build the NEXO Windows GUI launcher" ON)

if(WIN32 AND BUILD_NEXO_GUI)
    add_executable(NEXO WIN32
        UI/Nexo-Windows.cpp
        UI/5x5-Windows.cpp
        UI/Word-Windows.cpp
        UI/Numerical-Windows.cpp
        UI/Vanishing-Windows.cpp
        UI/4x4Tic-Tac-Toe-Windows.cpp
        UI/Memory-Windows.cpp
        UI/Pyramid-Windows.cpp
        UI/SUS-Windows.cpp
        UI/FourInRow-Windows.cpp
        UI/Misere_Windows.cpp
        UI/Dimond_Windows.cpp
        ${GAME_SOURCES}
    )
    target_include_directories(NEXO PRIVATE ${GAME_INCLUDE_DIRS})
    set_target_properties(NEXO PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/App"
    )
    if(MINGW)
        target_link_options(NEXO PRIVATE -static)
    endif()
endif()

# Copy game assets next to the build output.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/Assets")
configure_file(
    "${PROJECT_SOURCE_DIR}/Assets/text/dic.txt"
    "${CMAKE_BINARY_DIR}/Assets/text/dic.txt"
    COPYONLY
)
# ...and next to the executables (build/App/Assets), where the Word game also looks for it.
configure_file(
    "${PROJECT_SOURCE_DIR}/Assets/text/dic.txt"
    "${CMAKE_BINARY_DIR}/App/Assets/text/dic.txt"
    COPYONLY
)
