cmake_minimum_required(VERSION 3.21)
project(ArenaGUI VERSION 2.0.14 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W3 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
  add_compile_options($<$<CONFIG:Release>:-O3>)
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Svg Network Concurrent Multimedia)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(arena_core STATIC
  core/board.cpp
  engine/eval.cpp
  engine/search.cpp
  engine/book.cpp
)
target_include_directories(arena_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(arenaengine engine/main.cpp)
target_link_libraries(arenaengine PRIVATE arena_core)

add_executable(arena_perft tests/perft.cpp)
target_link_libraries(arena_perft PRIVATE arena_core)

add_executable(pgncheck tests/pgncheck.cpp)
target_link_libraries(pgncheck PRIVATE arena_core)

file(GLOB GUI_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/gui/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/gui/*.h ${CMAKE_CURRENT_SOURCE_DIR}/gui/dialogs/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/gui/dialogs/*.h)
add_executable(ArenaGUI WIN32 ${GUI_SOURCES} resources/arena.qrc resources/translations.qrc)
target_include_directories(ArenaGUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui)
target_compile_definitions(ArenaGUI PRIVATE ARENA_VERSION="${PROJECT_VERSION}")
target_link_libraries(ArenaGUI PRIVATE arena_core Qt6::Widgets Qt6::Svg Qt6::Network Qt6::Concurrent Qt6::Multimedia)

# Regenerate the Bulgarian catalog after changing UI strings:
#   cmake --build build2 --target update_translations
# The compiled .qm files are checked in so a normal build needs no Qt Linguist.
find_program(LUPDATE_EXECUTABLE lupdate)
find_program(LRELEASE_EXECUTABLE lrelease)
if(LUPDATE_EXECUTABLE AND LRELEASE_EXECUTABLE)
  add_custom_target(update_translations
    COMMAND "${LUPDATE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/gui"
            -recursive -extensions cpp,h -target-language bg_BG
            -ts "${CMAKE_CURRENT_SOURCE_DIR}/translations/arenagui_bg.ts"
    COMMAND "${LRELEASE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/translations/arenagui_bg.ts"
            -qm "${CMAKE_CURRENT_SOURCE_DIR}/resources/arenagui_bg.qm"
    COMMENT "Updating the Bulgarian translation"
    VERBATIM)
endif()

# Ship the engine next to the GUI and deploy Qt runtime.
add_custom_command(TARGET ArenaGUI POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:arenaengine> $<TARGET_FILE_DIR:ArenaGUI>
)
find_program(WINDEPLOYQT windeployqt HINTS ${QT6_INSTALL_PREFIX}/bin)
if(WINDEPLOYQT)
  add_custom_command(TARGET ArenaGUI POST_BUILD
    COMMAND ${WINDEPLOYQT} --no-translations --no-system-d3d-compiler --no-opengl-sw $<TARGET_FILE:ArenaGUI>
    COMMENT "Deploying Qt runtime")
endif()

# Keep the offscreen platform plugin available for headless self-tests.
set(_offscreen_plugin "${QT6_INSTALL_PREFIX}/share/qt6/plugins/platforms/qoffscreen.dll")
if(EXISTS "${_offscreen_plugin}")
  add_custom_command(TARGET ArenaGUI POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:ArenaGUI>/platforms
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_offscreen_plugin}" $<TARGET_FILE_DIR:ArenaGUI>/platforms/
    COMMENT "Adding offscreen QPA plugin")
endif()
