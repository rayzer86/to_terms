#define USE_LUA_54
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
//#include "lua_compat.h"
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#define TB_IMPL
#include "termbox2.h"
#include "entropi.h"

#define MAX_BROTT 9
#define MAX_TEXT 128

typedef enum {
    VY_MENY = 0,
    VY_GYM,
    VY_BROTT
} SpelVy;

typedef struct {
    int id;
    char namn[32];
    int energi;
    int nerve;
    int cash;
    int luck;
    int omen;
} Spelare;

typedef struct {
    char id[32];
    char namn[64];
    int nerve_cost;
    int risk;
    int cash_min;
    int cash_max;
} BrottInfo;

typedef struct {
    char titel[64];
    char plats[64];
    BrottInfo brott[MAX_BROTT];
    int antal_brott;
    char status[MAX_TEXT];
} VarldsData;

static void satt_status(VarldsData *v, const char *msg) {
    snprintf(v->status, sizeof(v->status), "%s", msg);
}

static sqlite3 *init_db(Spelare *p) {
    sqlite3 *db = NULL;
    char *err_msg = NULL;

    if (sqlite3_open("torn_spel.db", &db) != SQLITE_OK) {
        fprintf(stderr, "Kunde inte öppna SQLite-databas: %s\n",
                db ? sqlite3_errmsg(db) : "okänt fel");
        if (db) sqlite3_close(db);
        return NULL;
    }

    const char *create_sql =
        "CREATE TABLE IF NOT EXISTS spelare ("
        "  id INTEGER PRIMARY KEY,"
        "  namn TEXT NOT NULL,"
        "  energi INTEGER NOT NULL,"
        "  nerve INTEGER NOT NULL,"
        "  cash INTEGER NOT NULL"
        ");";

    if (sqlite3_exec(db, create_sql, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "SQL-fel vid tabellskapande: %s\n", err_msg);
        sqlite3_free(err_msg);
        sqlite3_close(db);
        return NULL;
    }

    p->id = 1;
    snprintf(p->namn, sizeof(p->namn), "Rayzer");
    p->energi = 100;
    p->nerve = 20;
    p->cash = 500;
    p->luck = 0;
    p->omen = 0;

    sqlite3_stmt *stmt = NULL;
    const char *select_sql = "SELECT namn, energi, nerve, cash FROM spelare WHERE id = 1;";
    if (sqlite3_prepare_v2(db, select_sql, -1, &stmt, NULL) == SQLITE_OK) {
        int rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
            const unsigned char *namn_txt = sqlite3_column_text(stmt, 0);
            if (namn_txt) {
                snprintf(p->namn, sizeof(p->namn), "%s", (const char *)namn_txt);
            }
            p->energi = sqlite3_column_int(stmt, 1);
            p->nerve  = sqlite3_column_int(stmt, 2);
            p->cash   = sqlite3_column_int(stmt, 3);
        } else {
            sqlite3_finalize(stmt);
            stmt = NULL;
            const char *insert_sql =
                "INSERT INTO spelare (id, namn, energi, nerve, cash) VALUES (?1, ?2, ?3, ?4, ?5);";
            if (sqlite3_prepare_v2(db, insert_sql, -1, &stmt, NULL) == SQLITE_OK) {
                sqlite3_bind_int(stmt, 1, p->id);
                sqlite3_bind_text(stmt, 2, p->namn, -1, SQLITE_STATIC);
                sqlite3_bind_int(stmt, 3, p->energi);
                sqlite3_bind_int(stmt, 4, p->nerve);
                sqlite3_bind_int(stmt, 5, p->cash);
                sqlite3_step(stmt);
            }
        }
    }
    if (stmt) sqlite3_finalize(stmt);

    return db;
}

static int spara_spelare(sqlite3 *db, const Spelare *p) {
    if (!db) return -1;

    sqlite3_stmt *stmt = NULL;
    const char *sql =
        "UPDATE spelare SET namn = ?1, energi = ?2, nerve = ?3, cash = ?4 WHERE id = ?5;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return -1;
    }

    sqlite3_bind_text(stmt, 1, p->namn, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, p->energi);
    sqlite3_bind_int(stmt, 3, p->nerve);
    sqlite3_bind_int(stmt, 4, p->cash);
    sqlite3_bind_int(stmt, 5, p->id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? 0 : -1;
}

static int ladda_varlds_skript(lua_State *L, VarldsData *v) {
    const char *sokvagar[] = {
        "scripts/world.lua",
        "build/scripts/world.lua",
        "../scripts/world.lua",
        "../to_terms/scripts/world.lua"
    };

    int laddad = 0;
    for (size_t i = 0; i < sizeof(sokvagar) / sizeof(sokvagar[0]); i++) {
        if (luaL_dofile(L, sokvagar[i]) == LUA_OK) {
            laddad = 1;
            break;
        }
        lua_pop(L, 1);
    }

    if (!laddad) {
        satt_status(v, "Kunde inte ladda world.lua.");
        return -1;
    }

    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        satt_status(v, "world.lua måste returnera en tabell.");
        return -1;
    }

    lua_pushvalue(L, -1);
    lua_setglobal(L, "World");

    snprintf(v->titel, sizeof(v->titel), "Terminalspel");
    snprintf(v->plats, sizeof(v->plats), "Okänd plats");
    v->antal_brott = 0;

    lua_getfield(L, -1, "meta");
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "titel");
        if (lua_isstring(L, -1)) {
            snprintf(v->titel, sizeof(v->titel), "%s", lua_tostring(L, -1));
        }
        lua_pop(L, 1);

        lua_getfield(L, -1, "plats");
        if (lua_isstring(L, -1)) {
            snprintf(v->plats, sizeof(v->plats), "%s", lua_tostring(L, -1));
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    lua_getfield(L, -1, "brott");
    if (lua_istable(L, -1)) {
        int len = (int)lua_rawlen(L, -1);
        if (len > MAX_BROTT) len = MAX_BROTT;

        for (int i = 1; i <= len; i++) {
            lua_rawgeti(L, -1, i);
            if (lua_istable(L, -1)) {
                BrottInfo *b = &v->brott[v->antal_brott];
                memset(b, 0, sizeof(*b));

                lua_getfield(L, -1, "id");
                if (lua_isstring(L, -1)) snprintf(b->id, sizeof(b->id), "%s", lua_tostring(L, -1));
                lua_pop(L, 1);

                lua_getfield(L, -1, "namn");
                if (lua_isstring(L, -1)) snprintf(b->namn, sizeof(b->namn), "%s", lua_tostring(L, -1));
                lua_pop(L, 1);

                lua_getfield(L, -1, "nerve_cost");
                if (lua_isinteger(L, -1)) b->nerve_cost = (int)lua_tointeger(L, -1);
                lua_pop(L, 1);

                lua_getfield(L, -1, "risk");
                if (lua_isinteger(L, -1)) b->risk = (int)lua_tointeger(L, -1);
                lua_pop(L, 1);

                lua_getfield(L, -1, "cash_min");
                if (lua_isinteger(L, -1)) b->cash_min = (int)lua_tointeger(L, -1);
                lua_pop(L, 1);

                lua_getfield(L, -1, "cash_max");
                if (lua_isinteger(L, -1)) b->cash_max = (int)lua_tointeger(L, -1);
                lua_pop(L, 1);

                v->antal_brott++;
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);

    lua_pop(L, 1);
    return 0;
}

static void kor_lua_brott(lua_State *L, Spelare *p, VarldsData *v, int index_1based) {
    lua_getglobal(L, "World");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        satt_status(v, "World-tabellen saknas i Lua.");
        return;
    }

    lua_getfield(L, -1, "utfor_brott");
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 2);
        satt_status(v, "Funktionen utfor_brott saknas i world.lua.");
        return;
    }

    entropi_seeda_lua(L);

    lua_pushinteger(L, index_1based);
    lua_pushinteger(L, p->nerve);
    lua_pushinteger(L, p->luck);
    lua_pushinteger(L, p->omen);

    if (lua_pcall(L, 4, 5, 0) != LUA_OK) {
        const char *err = lua_tostring(L, -1);
        satt_status(v, err ? err : "Lua-fel vid brott.");
        lua_pop(L, 2);
        return;
    }

    int lyckades     = lua_toboolean(L, -5);
    int kostnad      = (int)lua_tointeger(L, -4);
    int vinst        = (int)lua_tointeger(L, -3);
    int omen_delta   = (int)lua_tointeger(L, -2);
    const char *text = lua_tostring(L, -1);

    p->nerve -= kostnad;
    if (p->nerve < 0) p->nerve = 0;
    p->omen += omen_delta;

    char buf[MAX_TEXT];
    if (lyckades) {
        p->cash += vinst;
        snprintf(buf, sizeof(buf), "%s (+$%d, -%d nerve)",
                 text ? text : "Klart!", vinst, kostnad);
    } else {
        snprintf(buf, sizeof(buf), "%s (-%d nerve)",
                 text ? text : "Misslyckades.", kostnad);
    }
    satt_status(v, buf);

    lua_pop(L, 6);
}

static void rita_horisontell_linje(int x, int y, int len, uintattr_t fg, uintattr_t bg, uint32_t ch) {
    for (int i = 0; i < len; i++) {
        tb_set_cell(x + i, y, ch, fg, bg);
    }
}

int main(void) {
    Spelare spelare;
    sqlite3 *db = init_db(&spelare);
    if (!db) {
        return 1;
    }

    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "Kunde inte skapa Lua-state.\n");
        sqlite3_close(db);
        return 1;
    }
    luaL_openlibs(L);

    VarldsData varld;
    memset(&varld, 0, sizeof(varld));
    satt_status(&varld, "Redo. Välj ett alternativ.");
    ladda_varlds_skript(L, &varld);

    if (tb_init() < 0) {
        fprintf(stderr, "Kunde inte initiera Termbox2.\n");
        lua_close(L);
        sqlite3_close(db);
        return 1;
    }

    SpelVy vy = VY_MENY;
    struct tb_event ev;
    int running = 1;

    while (running) {
        tb_clear();
        int w = tb_width();
        int h = tb_height();

        rita_horisontell_linje(0, 0, w, TB_WHITE, TB_BLUE, ' ');
        char top_buf[256];
        snprintf(top_buf, sizeof(top_buf), " %s | %s | Energi: %d | Nerve: %d | Cash: $%d ",
                 varld.titel, spelare.namn, spelare.energi, spelare.nerve, spelare.cash);
        tb_print(0, 0, TB_WHITE | TB_BOLD, TB_BLUE, top_buf);

        if (w > 4 && h > 5) {
            if (vy == VY_MENY) {
                char plats_rad[128];
                snprintf(plats_rad, sizeof(plats_rad), "Plats: %s", varld.plats);
                tb_print(2, 2, TB_CYAN | TB_BOLD, TB_DEFAULT, plats_rad);

                tb_print(2, 4, TB_GREEN | TB_BOLD, TB_DEFAULT, "HUVUDMENY");
                tb_print(2, 6, TB_WHITE, TB_DEFAULT, "[1] Gymet (Träna - kostar 10 energi, ger +$50)");
                tb_print(2, 7, TB_WHITE, TB_DEFAULT, "[2] Brott (Kör uppdrag definierade i Lua)");
                tb_print(2, 9, TB_RED,   TB_DEFAULT, "[q] Spara och avsluta");
            } else if (vy == VY_GYM) {
                tb_print(2, 2, TB_YELLOW | TB_BOLD, TB_DEFAULT, "GYMET");
                tb_print(2, 4, TB_WHITE, TB_DEFAULT, "Skrotet ligger framme. Tryck [t] för att träna.");
                tb_print(2, 6, TB_CYAN,  TB_DEFAULT, "[b] Tillbaka till menyn");
            } else if (vy == VY_BROTT) {
                tb_print(2, 2, TB_RED | TB_BOLD, TB_DEFAULT, "BROTT");
                if (varld.antal_brott == 0) {
                    tb_print(2, 4, TB_WHITE, TB_DEFAULT, "Inga brott hittades i scripts/world.lua.");
                } else {
                    for (int i = 0; i < varld.antal_brott; i++) {
                        char rad[160];
                        snprintf(rad, sizeof(rad), "[%d] %s (Nerve: %d | Risk: %d%% | $%d-$%d)",
                                 i + 1,
                                 varld.brott[i].namn,
                                 varld.brott[i].nerve_cost,
                                 varld.brott[i].risk,
                                 varld.brott[i].cash_min,
                                 varld.brott[i].cash_max);
                        if (3 + i < h - 3) {
                            tb_print(2, 4 + i, TB_WHITE, TB_DEFAULT, rad);
                        }
                    }
                }
                if (h - 5 > 4) {
                    tb_print(2, h - 5, TB_CYAN, TB_DEFAULT, "[b] Tillbaka till menyn");
                }
            }

            if (h >= 4) {
                char status_rad[MAX_TEXT + 16];
                snprintf(status_rad, sizeof(status_rad), "Logg: %s", varld.status);
                tb_print(2, h - 3, TB_YELLOW, TB_DEFAULT, status_rad);
            }
        }

        if (h >= 2) {
            rita_horisontell_linje(0, h - 1, w, TB_WHITE, TB_BLUE, ' ');
            tb_print(1, h - 1, TB_WHITE, TB_BLUE, " [q] Avsluta  |  Ändra fönsterstorlek stöds ");
        }

        tb_present();

        if (tb_peek_event(&ev, 100) == TB_OK) {
            if (ev.type == TB_EVENT_RESIZE) {
                continue;
            } else if (ev.type == TB_EVENT_KEY) {
                if (ev.ch == 'q' || ev.ch == 'Q' || ev.key == TB_KEY_ESC) {
                    running = 0;
                    continue;
                }

                if (vy == VY_MENY) {
                    if (ev.ch == '1') {
                        vy = VY_GYM;
                        satt_status(&varld, "Välkommen till gymet.");
                    } else if (ev.ch == '2') {
                        vy = VY_BROTT;
                        satt_status(&varld, "Välj ett brott med siffra 1-9.");
                    }
                } else if (vy == VY_GYM) {
                    if (ev.ch == 'b' || ev.ch == 'B') {
                        vy = VY_MENY;
                    } else if (ev.ch == 't' || ev.ch == 'T') {
                        if (spelare.energi >= 10) {
                            spelare.energi -= 10;
                            spelare.cash += 50;
                            spara_spelare(db, &spelare);
                            satt_status(&varld, "Du körde ett pass (+$50, -10 energi).");
                        } else {
                            satt_status(&varld, "För lite energi kvar.");
                        }
                    }
                } else if (vy == VY_BROTT) {
                    if (ev.ch == 'b' || ev.ch == 'B') {
                        vy = VY_MENY;
                    } else if (ev.ch >= '1' && ev.ch <= '9') {
                        int idx = ev.ch - '1';
                        if (idx < varld.antal_brott) {
                            kor_lua_brott(L, &spelare, &varld, idx + 1);
                            spara_spelare(db, &spelare);
                        }
                    }
                }
            }
        }
    }

    spara_spelare(db, &spelare);
    tb_shutdown();
    lua_close(L);
    sqlite3_close(db);
    return 0;
}