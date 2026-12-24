#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h>                 // ← adicionar (sqrt/fmod/floor/cos/sin)
#include "lupi_functions.h"
#include "raylib.h"

#define TEXT_INPUT_QUEUE_SIZE 256

typedef struct {
    char bytes[5];
} TextInputEntry;

static TextInputEntry text_input_queue[TEXT_INPUT_QUEUE_SIZE];
static int text_input_head = 0;
static int text_input_tail = 0;
static int text_input_count = 0;

void lupi_functions_push_text_input(int codepoint) {
    if (codepoint <= 0 || codepoint > 0x10FFFF ||
        (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return;
        }

        char *out = text_input_queue[text_input_tail].bytes;
    int length = 0;

    if (codepoint <= 0x7F) {
        out[length++] = (char)codepoint;
    } else if (codepoint <= 0x7FF) {
        out[length++] = (char)(0xC0 | (codepoint >> 6));
        out[length++] = (char)(0x80 | (codepoint & 0x3F));
    } else if (codepoint <= 0xFFFF) {
        out[length++] = (char)(0xE0 | (codepoint >> 12));
        out[length++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
        out[length++] = (char)(0x80 | (codepoint & 0x3F));
    } else {
        out[length++] = (char)(0xF0 | (codepoint >> 18));
        out[length++] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
        out[length++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
        out[length++] = (char)(0x80 | (codepoint & 0x3F));
    }

    out[length] = '\0';

    if (text_input_count == TEXT_INPUT_QUEUE_SIZE) {
        // Keep the newest input if a game leaves text unread for too long.
        text_input_head = (text_input_head + 1) % TEXT_INPUT_QUEUE_SIZE;
        text_input_count--;
    }

    text_input_tail = (text_input_tail + 1) % TEXT_INPUT_QUEUE_SIZE;
    text_input_count++;
}

void lupi_functions_reset(void) {
    text_input_head = 0;
    text_input_tail = 0;
    text_input_count = 0;
}

//----------------------------------------------------------------------------------
// ui.mouse() -> x, y, buttons, wheel_x, wheel_y
// buttons: bit 0 = left, bit 1 = right.
// Wheel values are currently unsupported by the Lupi API and return 0.
//----------------------------------------------------------------------------------
int lua_mouse(lua_State *L) {
    if (!IsWindowReady()) {
        lua_pushinteger(L, 0);
        lua_pushinteger(L, 0);
        lua_pushinteger(L, 0);
        lua_pushinteger(L, 0);
        lua_pushinteger(L, 0);
        return 5;
    }

    Vector2 position = GetMousePosition();
    int buttons = 0;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        buttons |= 1;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        buttons |= 2;
    }

    // Raylib retorna um float; arredondamos para inteiro para o Lua.
    int wheel_y = (int)GetMouseWheelMove();
    int wheel_x = 0; // Raylib não fornece scroll horizontal por padrão.

    lua_pushinteger(L, (lua_Integer)position.x);
    lua_pushinteger(L, (lua_Integer)position.y);
    lua_pushinteger(L, buttons);
    lua_pushinteger(L, wheel_x);
    lua_pushinteger(L, wheel_y);
    return 5;
}

//----------------------------------------------------------------------------------
// ui.peektext() -> string ou nil
// Retorna o próximo caractere do buffer SEM consumi-lo.
//----------------------------------------------------------------------------------
int lua_peektext(lua_State *L) {
    if (text_input_count == 0) {
        return 0; // nil
    }
    // Retorna o caractere na posição atual da cabeça, sem avançar.
    lua_pushstring(L, text_input_queue[text_input_head].bytes);
    return 1;
}

//----------------------------------------------------------------------------------
// ui.readtext() -> next UTF-8 character from the keyboard text buffer, or nil
//----------------------------------------------------------------------------------
int lua_readtext(lua_State *L) {
    if (text_input_count == 0) {
        return 0;
    }

    lua_pushstring(L, text_input_queue[text_input_head].bytes);
    text_input_head = (text_input_head + 1) % TEXT_INPUT_QUEUE_SIZE;
    text_input_count--;
    return 1;
}

//----------------------------------------------------------------------------------
// Native Lupi compatibility helpers
//
// These replace the temporary Lua files:
//   - lupinho-compat.lua  -> Sprites.find
//   - palt-hex-compat.lua -> Palette.rgb / Palette.hex
//
// The behavior follows the supplied Lua implementations. The helpers live in
// the Lupinho runtime so games no longer need to load these compatibility files.
//----------------------------------------------------------------------------------

static int lua_sprites_find_recursive(lua_State *L, int table_index, const char *name, int visited_index) {
    table_index = lua_absindex(L, table_index);
    visited_index = lua_absindex(L, visited_index);

    if (!lua_istable(L, table_index)) {
        return 0;
    }

    // Avoid revisiting the same table (Sprites may contain shared tables/cycles).
    lua_pushvalue(L, table_index);
    lua_rawget(L, visited_index);
    if (lua_toboolean(L, -1)) {
        lua_pop(L, 1);
        return 0;
    }
    lua_pop(L, 1);

    lua_pushvalue(L, table_index);
    lua_pushboolean(L, 1);
    lua_rawset(L, visited_index);

    // First, match the requested name at this level.
    lua_pushnil(L);
    while (lua_next(L, table_index) != 0) {
        // Stack: ... key, value
        if (lua_isstring(L, -2) &&
            strcmp(lua_tostring(L, -2), name) == 0 &&
            lua_istable(L, -1)) {
            // The value is already the top stack item. Returning 1 returns it.
            return 1;
            }
            lua_pop(L, 1); // value; keep key for lua_next
    }

    // Then recurse into child tables.
    lua_pushnil(L);
    while (lua_next(L, table_index) != 0) {
        // Stack: ... key, value
        if (lua_istable(L, -1)) {
            if (lua_sprites_find_recursive(L, -1, name, visited_index)) {
                // Recursive call leaves the found table as the top stack item.
                // Any iteration bookkeeping below it is discarded automatically
                // when this C function returns its single result.
                return 1;
            }
        }
        lua_pop(L, 1); // value; keep key for lua_next
    }

    return 0;
}

int lua_sprites_find(lua_State *L) {
    const char *path = luaL_checkstring(L, 1);

    lua_getglobal(L, "Sprites");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        return luaL_error(L, "Sprites.find: sprite não encontrado: %s", path);
    }

    // Direct path traversal, matching the supplied Lua implementation:
    // for part in string.gmatch(path, "[^/]+") do current = current[part] end
    int current_index = lua_gettop(L);
    const char *cursor = path;
    char part[256];
    bool direct_failed = false;

    while (*cursor != '\0') {
        size_t len = 0;
        while (cursor[len] != '\0' && cursor[len] != '/') {
            len++;
        }

        if (len == 0 || len >= sizeof(part)) {
            direct_failed = true;
            break;
        }

        memcpy(part, cursor, len);
        part[len] = '\0';

        if (!lua_istable(L, current_index)) {
            direct_failed = true;
            break;
        }

        lua_getfield(L, current_index, part);
        if (!lua_istable(L, -1)) {
            lua_pop(L, 1);
            direct_failed = true;
            break;
        }

        // Replace the current table with the next table without leaving
        // temporary values on the stack.
        lua_replace(L, current_index);

        cursor += len;
        if (*cursor == '/') {
            cursor++;
        }
    }

    if (!direct_failed && lua_istable(L, current_index)) {
        // The sprite table is the only result returned by this function.
        return 1;
    }

    lua_pop(L, 1); // failed direct result (Sprites)

    // Fallback: search by the final path component, exactly like the supplied
    // Lua compatibility function.
    const char *last_slash = strrchr(path, '/');
    const char *name = last_slash ? last_slash + 1 : path;

    if (*name != '\0') {
        lua_getglobal(L, "Sprites");
        if (lua_istable(L, -1)) {
            int sprites_index = lua_gettop(L);
            lua_newtable(L);
            int visited_index = lua_gettop(L);

            if (lua_sprites_find_recursive(L, sprites_index, name, visited_index)) {
                // The found sprite table is the top stack item.
                return 1;
            }

            lua_pop(L, 1); // visited
        }
        lua_pop(L, 1); // Sprites
    }

    return luaL_error(L, "Sprites.find: sprite não encontrado: %s", path);
}

void lupi_palette_reset_caches(lua_State *L);

int lua_palette_rgb(lua_State *L) {
    int r = (int)luaL_checknumber(L, 1);
    int g = (int)luaL_checknumber(L, 2);
    int b = (int)luaL_checknumber(L, 3);

    uint32_t key = ((uint32_t)(r & 0xFF) << 16) |
    ((uint32_t)(g & 0xFF) << 8) |
    (uint32_t)(b & 0xFF);

    // Private cache table in the Lua registry.
    lua_pushlightuserdata(L, (void *)&lua_palette_rgb);
    lua_rawget(L, LUA_REGISTRYINDEX);
    if (lua_istable(L, -1)) {
        lua_pushinteger(L, (lua_Integer)key);
        lua_rawget(L, -2);
        if (!lua_isnil(L, -1)) {
            return 1;
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    int best_idx = 1;
    int64_t min_dist = INT64_MAX;

    lua_getglobal(L, "Palette");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        lua_pushinteger(L, 0);
        return 1;
    }

    size_t palette_len = lua_rawlen(L, -1);
    for (size_t i = 1; i <= palette_len; i++) {
        lua_rawgeti(L, -1, (lua_Integer)i);
        if (lua_isnumber(L, -1)) {
            uint32_t value = (uint32_t)lua_tointeger(L, -1);

            // Exact conversion from the supplied palt-hex-compat.lua.
            int b5 = (int)((value / 1024U) % 32U);
            int g5 = (int)((value / 32U) % 32U);
            int r5 = (int)(value % 32U);

            int cr = r5 * 8 + r5 / 4;
            int cg = g5 * 8 + g5 / 4;
            int cb = b5 * 8 + b5 / 4;

            int dr = cr - r;
            int dg = cg - g;
            int db = cb - b;
            int64_t dist = (int64_t)dr * dr + (int64_t)dg * dg + (int64_t)db * db;

            if (dist < min_dist) {
                min_dist = dist;
                best_idx = (int)i;
            }
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1); // Palette

    lua_pushinteger(L, (lua_Integer)(best_idx - 1));
    lua_pushlightuserdata(L, (void *)&lua_palette_rgb);
    lua_rawget(L, LUA_REGISTRYINDEX);
    if (lua_istable(L, -1)) {
        lua_pushinteger(L, (lua_Integer)key);
        lua_pushvalue(L, -3); // result
        lua_rawset(L, -3);
    }
    lua_pop(L, 1); // cache table

    return 1;
}

int lua_palette_hex(lua_State *L) {
    // Cache is keyed by the original Lua value, just like the supplied Lua code.
    lua_pushlightuserdata(L, (void *)&lua_palette_hex);
    lua_rawget(L, LUA_REGISTRYINDEX);
    if (lua_istable(L, -1)) {
        lua_pushvalue(L, 1);
        lua_rawget(L, -2);
        if (!lua_isnil(L, -1)) {
            return 1;
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    int r = 0, g = 0, b = 0;

    if (lua_isnumber(L, 1)) {
        lua_Integer number = lua_tointeger(L, 1);
        r = (int)((number / 65536) % 256);
        g = (int)((number / 256) % 256);
        b = (int)(number % 256);
    } else if (lua_isstring(L, 1)) {
        const char *value = lua_tostring(L, 1);
        size_t len = strlen(value);
        const char *clean = value;

        if (len > 0 && clean[0] == '#') {
            clean++;
        }
        if (clean[0] == '0' && (clean[1] == 'x' || clean[1] == 'X')) {
            clean += 2;
        }

        char *end = NULL;
        unsigned long number = strtoul(clean, &end, 16);
        if (end == clean || *end != '\0') {
            lua_pushinteger(L, 0);
            return 1;
        }

        r = (int)((number / 65536UL) % 256UL);
        g = (int)((number / 256UL) % 256UL);
        b = (int)(number % 256UL);
    } else {
        lua_pushinteger(L, 0);
        return 1;
    }

    lua_pushcfunction(L, lua_palette_rgb);
    lua_pushinteger(L, r);
    lua_pushinteger(L, g);
    lua_pushinteger(L, b);
    lua_call(L, 3, 1);

    lua_pushlightuserdata(L, (void *)&lua_palette_hex);
    lua_rawget(L, LUA_REGISTRYINDEX);
    if (lua_istable(L, -1)) {
        lua_pushvalue(L, 1);
        lua_pushvalue(L, -3); // result
        lua_rawset(L, -3);
    }
    lua_pop(L, 1); // cache table

    return 1;
}

void lupi_palette_reset_caches(lua_State *L) {
    lua_pushlightuserdata(L, (void *)&lua_palette_rgb);
    lua_newtable(L);
    lua_rawset(L, LUA_REGISTRYINDEX);

    lua_pushlightuserdata(L, (void *)&lua_palette_hex);
    lua_newtable(L);
    lua_rawset(L, LUA_REGISTRYINDEX);
}

//----------------------------------------------------------------------------------
// Keep Palette.rgb / Palette.hex available without making them enumerable palette
// entries. Some games iterate over Palette with pairs(Palette) and expect every
// entry returned by that loop to be a numeric color.
//
// The compatibility functions therefore live in Palette's __index table instead
// of being stored directly in Palette. This preserves:
//     Palette.hex(...)
//     Palette.rgb(...)
// while keeping pairs(Palette) limited to the actual palette colors.
//----------------------------------------------------------------------------------
void lupi_palette_install_helpers(lua_State *L) {
    lua_getglobal(L, "Palette");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        return;
    }

    int palette_index = lua_gettop(L);
    lupi_palette_reset_caches(L);

    // lua_getmetatable() pushes the metatable only when one exists.
    // Do not pop here when it returns false: the Palette table is still
    // below the top of the stack and must remain available as palette_index.
    if (!lua_getmetatable(L, palette_index)) {
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setmetatable(L, palette_index);
    }

    int metatable_index = lua_gettop(L);

    lua_getfield(L, metatable_index, "__index");

    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushcfunction(L, lua_palette_rgb);
        lua_setfield(L, -2, "rgb");
        lua_pushcfunction(L, lua_palette_hex);
        lua_setfield(L, -2, "hex");
        lua_setfield(L, metatable_index, "__index");
    } else if (lua_istable(L, -1)) {
        lua_pushcfunction(L, lua_palette_rgb);
        lua_setfield(L, -2, "rgb");
        lua_pushcfunction(L, lua_palette_hex);
        lua_setfield(L, -2, "hex");
        lua_pop(L, 1);
    } else {
        // If the game already uses a function as __index, keep that behavior
        // untouched. The compatibility helpers cannot be inserted into a
        // function-valued __index without wrapping game code, so only install
        // them directly as a last-resort fallback.
        lua_pop(L, 1);
        lua_pushcfunction(L, lua_palette_rgb);
        lua_setfield(L, palette_index, "rgb");
        lua_pushcfunction(L, lua_palette_hex);
        lua_setfield(L, palette_index, "hex");
    }

    lua_pop(L, 1); // metatable
    lua_pop(L, 1); // Palette
}

/* ============================================================================
 * Pacote util (firmware 0.6.8+) — centralizado aqui. Aditivo: não toca o legado.
 * ==========================================================================*/

/* Switch de firmware. Padrão: mais novo. Jogos legados opt-in via LUPI_FIRMWARE. */
static LupiFirmwareVersion lupi_fw_version = LUPI_FW_0_7_5;

void lupi_firmware_set_version(LupiFirmwareVersion v) { lupi_fw_version = v; }
LupiFirmwareVersion lupi_firmware_get_version(void) { return lupi_fw_version; }

static const char *lupi_firmware_label(void) {
    switch (lupi_fw_version) {
        case LUPI_FW_0_6_7: return "LEGADO (0.6.7)";
        case LUPI_FW_0_6_8: return "ATUAL (0.6.8)";
        case LUPI_FW_0_7_0: return "ATUAL (0.7.0)";
        default:            return "ATUAL (0.7.5)";
    }
}

void lupi_firmware_configure_from_lua(lua_State *L) {
    int definido = 0;
    lua_getglobal(L, "LUPI_FIRMWARE");
    if (lua_isstring(L, -1)) {
        definido = 1;
        const char *s = lua_tostring(L, -1);
        if (strcmp(s, "0.6.7") == 0 || strcmp(s, "legacy") == 0 ||
            strcmp(s, "legado") == 0) lupi_fw_version = LUPI_FW_0_6_7;
        else if (strcmp(s, "0.6.8") == 0) lupi_fw_version = LUPI_FW_0_6_8;
        else if (strcmp(s, "0.7.0") == 0) lupi_fw_version = LUPI_FW_0_7_0;
        else if (strcmp(s, "0.7.5") == 0) lupi_fw_version = LUPI_FW_0_7_5;
    }
    lua_pop(L, 1);
    /* Ao inserir um jogo, informa no log se ele roda como legado ou atual. */
    printf(
        "[Lupi] Firmware do jogo: %s%s\n",
        lupi_firmware_label(),
        definido ? "" : " | LUPI_FIRMWARE ausente, padrao ATUAL"
    );
}

/* Lê campo numérico obrigatório; erro nomeia o campo faltante (docs util). */
static lua_Number util_field(lua_State *L, int idx, const char *field, const char *fn) {
    lua_getfield(L, idx, field);
    if (!lua_isnumber(L, -1)) {
        return (lua_Number)luaL_error(L, "%s: campo '%s' faltando ou inválido", fn, field);
    }
    lua_Number v = lua_tonumber(L, -1);
    lua_pop(L, 1);
    return v;
}

/* Devolve vetor: preenche a tabela de saída (out_idx>0) ou cria uma nova. */
static int util_push_vec(lua_State *L, int out_idx, lua_Number x, lua_Number y) {
    if (out_idx > 0) lua_pushvalue(L, out_idx);
    else lua_newtable(L);
    lua_pushnumber(L, x); lua_setfield(L, -2, "x");
    lua_pushnumber(L, y); lua_setfield(L, -2, "y");
    return 1;
}

static int lua_util_clamp(lua_State *L) {
    lua_Number v = luaL_checknumber(L, 1), a = luaL_checknumber(L, 2), b = luaL_checknumber(L, 3);
    lua_Number lo = a < b ? a : b, hi = a < b ? b : a;
    lua_pushnumber(L, v < lo ? lo : (v > hi ? hi : v));
    return 1;
}
static int lua_util_sign(lua_State *L) {
    lua_Number v = luaL_checknumber(L, 1);
    lua_pushinteger(L, v > 0 ? 1 : (v < 0 ? -1 : 0));
    return 1;
}
static int lua_util_round(lua_State *L) {
    lua_pushnumber(L, floor(luaL_checknumber(L, 1) + 0.5));
    return 1;
}
static int lua_util_approach(lua_State *L) {
    lua_Number cur = luaL_checknumber(L, 1), target = luaL_checknumber(L, 2), d = luaL_checknumber(L, 3);
    if (d < 0) d = -d;
    if (cur < target) { cur += d; if (cur > target) cur = target; }
    else { cur -= d; if (cur < target) cur = target; }
    lua_pushnumber(L, cur);
    return 1;
}
static int lua_util_lerp(lua_State *L) {
    lua_Number a = luaL_checknumber(L, 1), b = luaL_checknumber(L, 2), t = luaL_checknumber(L, 3);
    lua_pushnumber(L, a + (b - a) * t);
    return 1;
}
static int lua_util_wrap(lua_State *L) {
    lua_Number v = luaL_checknumber(L, 1), lo = luaL_checknumber(L, 2), hi = luaL_checknumber(L, 3);
    lua_Number range = hi - lo;
    if (range <= 0) { lua_pushnumber(L, lo); return 1; }
    lua_Number r = fmod(v - lo, range);
    if (r < 0) r += range;
    lua_pushnumber(L, lo + r);   /* [lo, hi) — nunca alcança hi */
    return 1;
}
static int lua_util_flash(lua_State *L) {
    lua_Number frame = luaL_checknumber(L, 1), hz = luaL_checknumber(L, 2);
    if (hz <= 0) { lua_pushboolean(L, 1); return 1; }
    lua_Number half = floor(frame * hz / 30.0);   /* 60 FPS: 2*hz meios-ciclos/s */
    lua_pushboolean(L, fmod(half, 2.0) == 0.0);    /* true no frame 0 */
    return 1;
}
static int lua_util_remap(lua_State *L) {
    lua_Number v = luaL_checknumber(L, 1), a1 = luaL_checknumber(L, 2), b1 = luaL_checknumber(L, 3);
    lua_Number a2 = luaL_checknumber(L, 4), b2 = luaL_checknumber(L, 5);
    if (b1 == a1) { lua_pushnumber(L, a2); return 1; }
    lua_pushnumber(L, a2 + (b2 - a2) * ((v - a1) / (b1 - a1)));
    return 1;
}
static int lua_util_vec_normalize(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_Number x = util_field(L, 1, "x", "util.vec_normalize");
    lua_Number y = util_field(L, 1, "y", "util.vec_normalize");
    lua_Number len = sqrt(x * x + y * y), nx = 0, ny = 0;
    if (len > 0) { nx = x / len; ny = y / len; }
    int out = (lua_gettop(L) >= 2 && lua_istable(L, 2)) ? 2 : 0;
    return util_push_vec(L, out, nx, ny);
}
static int lua_util_vec_dist_sq(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number dx = util_field(L, 1, "x", "util.vec_dist_sq") - util_field(L, 2, "x", "util.vec_dist_sq");
    lua_Number dy = util_field(L, 1, "y", "util.vec_dist_sq") - util_field(L, 2, "y", "util.vec_dist_sq");
    lua_pushnumber(L, dx * dx + dy * dy);
    return 1;
}
static int lua_util_vec_dist(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number dx = util_field(L, 1, "x", "util.vec_dist") - util_field(L, 2, "x", "util.vec_dist");
    lua_Number dy = util_field(L, 1, "y", "util.vec_dist") - util_field(L, 2, "y", "util.vec_dist");
    lua_pushnumber(L, sqrt(dx * dx + dy * dy));
    return 1;
}
static int lua_util_vec_from_angle(lua_State *L) {
    lua_Number ang = luaL_checknumber(L, 1), len = 1.0;
    int out = 0, top = lua_gettop(L);
    if (top >= 2) { if (lua_istable(L, 2)) out = 2; else len = luaL_checknumber(L, 2); }
    if (top >= 3 && lua_istable(L, 3)) out = 3;
    return util_push_vec(L, out, cos(ang) * len, sin(ang) * len);
}
static int lua_util_point_in_rect(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number px = util_field(L, 1, "x", "util.point_in_rect"), py = util_field(L, 1, "y", "util.point_in_rect");
    lua_Number rx = util_field(L, 2, "x", "util.point_in_rect"), ry = util_field(L, 2, "y", "util.point_in_rect");
    lua_Number rw = util_field(L, 2, "w", "util.point_in_rect"), rh = util_field(L, 2, "h", "util.point_in_rect");
    lua_pushboolean(L, px >= rx && px < rx + rw && py >= ry && py < ry + rh);
    return 1;
}
static int lua_util_point_in_circ(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number dx = util_field(L, 1, "x", "util.point_in_circ") - util_field(L, 2, "x", "util.point_in_circ");
    lua_Number dy = util_field(L, 1, "y", "util.point_in_circ") - util_field(L, 2, "y", "util.point_in_circ");
    lua_Number cr = util_field(L, 2, "r", "util.point_in_circ");
    lua_pushboolean(L, dx * dx + dy * dy <= cr * cr);
    return 1;
}
static int lua_util_rect_overlap(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number ax = util_field(L, 1, "x", "util.rect_overlap"), ay = util_field(L, 1, "y", "util.rect_overlap");
    lua_Number aw = util_field(L, 1, "w", "util.rect_overlap"), ah = util_field(L, 1, "h", "util.rect_overlap");
    lua_Number bx = util_field(L, 2, "x", "util.rect_overlap"), by = util_field(L, 2, "y", "util.rect_overlap");
    lua_Number bw = util_field(L, 2, "w", "util.rect_overlap"), bh = util_field(L, 2, "h", "util.rect_overlap");
    lua_pushboolean(L, ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by);
    return 1;
}
static int lua_util_circ_overlap(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number dx = util_field(L, 1, "x", "util.circ_overlap") - util_field(L, 2, "x", "util.circ_overlap");
    lua_Number dy = util_field(L, 1, "y", "util.circ_overlap") - util_field(L, 2, "y", "util.circ_overlap");
    lua_Number rr = util_field(L, 1, "r", "util.circ_overlap") + util_field(L, 2, "r", "util.circ_overlap");
    lua_pushboolean(L, dx * dx + dy * dy <= rr * rr);
    return 1;
}
static int lua_util_circ_rect_overlap(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE); luaL_checktype(L, 2, LUA_TTABLE);
    lua_Number cx = util_field(L, 1, "x", "util.circ_rect_overlap"), cy = util_field(L, 1, "y", "util.circ_rect_overlap");
    lua_Number cr = util_field(L, 1, "r", "util.circ_rect_overlap");
    lua_Number rx = util_field(L, 2, "x", "util.circ_rect_overlap"), ry = util_field(L, 2, "y", "util.circ_rect_overlap");
    lua_Number rw = util_field(L, 2, "w", "util.circ_rect_overlap"), rh = util_field(L, 2, "h", "util.circ_rect_overlap");
    lua_Number nx = cx < rx ? rx : (cx > rx + rw ? rx + rw : cx);
    lua_Number ny = cy < ry ? ry : (cy > ry + rh ? ry + rh : cy);
    lua_Number dx = cx - nx, dy = cy - ny;
    lua_pushboolean(L, dx * dx + dy * dy <= cr * cr);
    return 1;
}

static const luaL_Reg lupi_util_lib[] = {
    {"clamp", lua_util_clamp}, {"sign", lua_util_sign}, {"round", lua_util_round},
    {"approach", lua_util_approach}, {"lerp", lua_util_lerp}, {"wrap", lua_util_wrap},
    {"flash", lua_util_flash}, {"remap", lua_util_remap},
    {"vec_normalize", lua_util_vec_normalize}, {"vec_dist", lua_util_vec_dist},
    {"vec_dist_sq", lua_util_vec_dist_sq}, {"vec_from_angle", lua_util_vec_from_angle},
    {"point_in_rect", lua_util_point_in_rect}, {"point_in_circ", lua_util_point_in_circ},
    {"rect_overlap", lua_util_rect_overlap}, {"circ_overlap", lua_util_circ_overlap},
    {"circ_rect_overlap", lua_util_circ_rect_overlap},
    {NULL, NULL}
};

void lupi_functions_register(lua_State *L) {
    /* util é aditivo: registrado sempre. O switch legado×novo gateia COMPORTAMENTO
     * em tempo de chamada (lupi_firmware_get_version), não a presença de APIs novas. */
    luaL_newlib(L, lupi_util_lib);
    lua_setglobal(L, "util");
}
