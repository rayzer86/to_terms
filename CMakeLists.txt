cmake_minimum_required(VERSION 3.16)
project(terminal_world C)
include(GNUInstallDirs)

add_executable(terminal_world src/main.c)

target_include_directories(
  terminal_world PRIVATE ${CMAKE_SOURCE_DIR}/include
                         ${CMAKE_SOURCE_DIR}/third_party)

set(LUA_DIR "${CMAKE_SOURCE_DIR}/third_party/lua/src")
file(GLOB LUA_SOURCES "${LUA_DIR}/*.c")
list(REMOVE_ITEM LUA_SOURCES "${LUA_DIR}/onelua.c")

add_library(lua_static STATIC ${LUA_SOURCES})
target_include_directories(lua_static PUBLIC ${LUA_DIR})
target_compile_options(lua_static PRIVATE -std=c99)
target_compile_definitions(lua_static PRIVATE LUA_USE_LINUX)
target_link_libraries(lua_static PUBLIC m dl)
target_link_libraries(terminal_world PRIVATE lua_static)

set(SQLITE_DIR "${CMAKE_SOURCE_DIR}/third_party/sqlite3")

add_library(sqlite3_static STATIC "${SQLITE_DIR}/sqlite3.c")
target_include_directories(sqlite3_static PUBLIC "${SQLITE_DIR}")

target_link_libraries(sqlite3_static PUBLIC pthread dl m)
target_link_libraries(terminal_world PRIVATE sqlite3_static)

target_link_libraries(terminal_world PRIVATE sqlite3 pthread dl m)

# Kopiera skript till build-katalogen vid bygge
add_custom_target(
  copy_scripts ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/scripts
          ${CMAKE_BINARY_DIR}/scripts)
add_dependencies(terminal_world copy_scripts)

if(NOT MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
  add_custom_command(TARGET terminal_world POST_BUILD
    COMMAND "${CMAKE_STRIP}" "$<TARGET_FILE:terminal_world>"
    COMMENT "Stripping debug symbols from terminal_world"
  )
endif()