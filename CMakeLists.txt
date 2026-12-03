cmake_minimum_required(VERSION 3.16)
project(terminal_world C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(terminal_world
    src/main.c
)

target_include_directories(terminal_world PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party
)

# --- 1. Lua som submodul i third_party/lua ---
set(LUA_DIR "${CMAKE_SOURCE_DIR}/third_party/lua")
if(EXISTS "${LUA_DIR}/lapi.c")
    set(LUA_SOURCES
        ${LUA_DIR}/lapi.c
        ${LUA_DIR}/lcode.c
        ${LUA_DIR}/lctype.c
        ${LUA_DIR}/ldebug.c
        ${LUA_DIR}/ldo.c
        ${LUA_DIR}/ldump.c
        ${LUA_DIR}/lfunc.c
        ${LUA_DIR}/lgc.c
        ${LUA_DIR}/llex.c
        ${LUA_DIR}/lmem.c
        ${LUA_DIR}/lobject.c
        ${LUA_DIR}/lopcodes.c
        ${LUA_DIR}/lparser.c
        ${LUA_DIR}/lstate.c
        ${LUA_DIR}/lstring.c
        ${LUA_DIR}/ltable.c
        ${LUA_DIR}/ltm.c
        ${LUA_DIR}/lundump.c
        ${LUA_DIR}/lvm.c
        ${LUA_DIR}/lzio.c
        ${LUA_DIR}/lauxlib.c
        ${LUA_DIR}/lbaselib.c
        ${LUA_DIR}/ldblib.c
        ${LUA_DIR}/liolib.c
        ${LUA_DIR}/lmathlib.c
        ${LUA_DIR}/loslib.c
        ${LUA_DIR}/ltablib.c
        ${LUA_DIR}/lstrlib.c
        ${LUA_DIR}/lutf8lib.c
        ${LUA_DIR}/loadlib.c
        ${LUA_DIR}/lcorolib.c
        ${LUA_DIR}/linit.c
    )

    add_library(lua_static STATIC ${LUA_SOURCES})
    target_include_directories(lua_static PUBLIC ${LUA_DIR})

    if(UNIX AND NOT APPLE)
        target_compile_definitions(lua_static PRIVATE LUA_USE_LINUX)
        target_link_libraries(lua_static PUBLIC m dl)
    elseif(APPLE)
        target_compile_definitions(lua_static PRIVATE LUA_USE_MACOSX)
        target_link_libraries(lua_static PUBLIC m)
    endif()

    target_link_libraries(terminal_world PRIVATE lua_static)
else()
    message(FATAL_ERROR "Hittade inte third_party/lua. Kör 'git submodule update --init --recursive'.")
endif()

# --- 2. SQLite3: lokal amalgamation i third_party/sqlite3 om den finns, annars systemets ---
set(SQLITE_DIR "${CMAKE_SOURCE_DIR}/third_party/sqlite3")
if(EXISTS "${SQLITE_DIR}/sqlite3.c" AND EXISTS "${SQLITE_DIR}/sqlite3.h")
    add_library(sqlite3_static STATIC "${SQLITE_DIR}/sqlite3.c")
    target_include_directories(sqlite3_static PUBLIC "${SQLITE_DIR}")
    if(UNIX AND NOT APPLE)
        target_link_libraries(sqlite3_static PUBLIC pthread dl m)
    endif()
    target_link_libraries(terminal_world PRIVATE sqlite3_static)
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SQLITE3 QUIET sqlite3)
    endif()
    if(SQLITE3_FOUND)
        target_include_directories(terminal_world PRIVATE ${SQLITE3_INCLUDE_DIRS})
        target_link_libraries(terminal_world PRIVATE ${SQLITE3_LIBRARIES})
    else()
        target_link_libraries(terminal_world PRIVATE sqlite3 pthread dl m)
    endif()
endif()

# Kopiera skript till build-katalogen vid bygge
add_custom_target(copy_scripts ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/scripts
            ${CMAKE_BINARY_DIR}/scripts
)
add_dependencies(terminal_world copy_scripts)
