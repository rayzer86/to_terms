cmake_minimum_required(VERSION 3.16)
project(terminal_world C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig QUIET)

if(PkgConfig_FOUND)
    pkg_check_modules(SQLITE3 REQUIRED sqlite3)
    pkg_check_modules(LUA LUA54 lua5.4 lua53 lua5.3 lua)
endif()

add_executable(terminal_world
    src/main.c
)

target_include_directories(terminal_world PRIVATE
    third_party
)

if(SQLITE3_FOUND)
    target_include_directories(terminal_world PRIVATE ${SQLITE3_INCLUDE_DIRS})
    target_link_libraries(terminal_world PRIVATE ${SQLITE3_LIBRARIES})
else()
    target_link_libraries(terminal_world PRIVATE sqlite3)
endif()

if(LUA_FOUND)
    target_include_directories(terminal_world PRIVATE ${LUA_INCLUDE_DIRS})
    target_link_libraries(terminal_world PRIVATE ${LUA_LIBRARIES})
else()
    find_library(LUA_LIB NAMES lua5.4 lua54 lua5.3 lua53 lua)
    if(NOT LUA_LIB)
        message(FATAL_ERROR "Kunde inte hitta Lua-biblioteket. Installera t.ex. liblua5.4-dev.")
    endif()
    target_link_libraries(terminal_world PRIVATE ${LUA_LIB} m)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(terminal_world PRIVATE m)
endif()

add_custom_target(copy_scripts ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/scripts
            ${CMAKE_BINARY_DIR}/scripts
)
add_dependencies(terminal_world copy_scripts)