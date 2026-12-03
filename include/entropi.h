
#ifndef TO_TERMS_ENTROPI_H
#define TO_TERMS_ENTROPI_H

#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#if defined(__linux__)
#include <sys/random.h>
#endif

#include "lua.h"
#include "lauxlib.h"

static inline uint64_t entropi_u64(void) {
    uint64_t v = 0;
    size_t got = 0;

#if defined(__linux__)
    while (got < sizeof(v)) {
        ssize_t r = getrandom(((uint8_t *)&v) + got, sizeof(v) - got, 0);
        if (r < 0) {
            got = 0;
            break;
        }
        got += (size_t)r;
    }
#endif

    if (got < sizeof(v)) {
        int fd = open("/dev/urandom", O_RDONLY);
        if (fd >= 0) {
            size_t off = 0;
            while (off < sizeof(v)) {
                ssize_t r = read(fd, ((uint8_t *)&v) + off, sizeof(v) - off);
                if (r <= 0) {
                    v = 0;
                    break;
                }
                off += (size_t)r;
            }
            close(fd);
        }
    }

    if (v == 0) {
        uint64_t t = (uint64_t)time(NULL);
        uint64_t p = (uint64_t)(uintptr_t)&v;
        v = t ^ (p << 13) ^ (t >> 7);
        if (v == 0) v = 0x9e3779b97f4a7c15ULL;
    }

    return v;
}

static inline int entropi_intervall(int min_val, int max_val) {
    if (max_val <= min_val) return min_val;

    uint64_t span = (uint64_t)(max_val - min_val) + 1ULL;
    uint64_t limit = UINT64_MAX - (UINT64_MAX % span);
    uint64_t r = 0;

    do {
        r = entropi_u64();
    } while (r >= limit);

    return min_val + (int)(r % span);
}

static inline void entropi_seeda_lua(lua_State *L) {
    if (!L) return;

    uint64_t seed = entropi_u64();
    lua_getglobal(L, "math");
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "randomseed");
        if (lua_isfunction(L, -1)) {
            lua_pushinteger(L, (lua_Integer)seed);
            if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
                lua_pop(L, 1);
            }
        } else {
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

#endif /* TO_TERMS_ENTROPI_H */