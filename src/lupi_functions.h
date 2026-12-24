#ifndef LUPI_FUNCTIONS_H
#define LUPI_FUNCTIONS_H

#include <lua.h>
#include <lauxlib.h>

void lupi_functions_reset(void);
void lupi_functions_push_text_input(int codepoint);

int lua_mouse(lua_State *L);
int lua_peektext(lua_State *L);
int lua_readtext(lua_State *L);

int lua_sprites_find(lua_State *L);
int lua_palette_rgb(lua_State *L);
int lua_palette_hex(lua_State *L);
void lupi_palette_reset_caches(lua_State *L);
void lupi_palette_install_helpers(lua_State *L);

void lupi_palette_install_helpers(lua_State *L);

/* Switch de firmware legado×novo (mantido até ~Lupi 1.0). */
typedef enum {
    LUPI_FW_0_6_7 = 0,   /* legado */
    LUPI_FW_0_6_8 = 68,
    LUPI_FW_0_7_0 = 70,
    LUPI_FW_0_7_5 = 75
} LupiFirmwareVersion;

void lupi_functions_register(lua_State *L);            /* registra util (0.6.8+) */
void lupi_firmware_set_version(LupiFirmwareVersion v);
LupiFirmwareVersion lupi_firmware_get_version(void);
void lupi_firmware_configure_from_lua(lua_State *L);   /* lê LUPI_FIRMWARE */
#endif // LUPI_FUNCTIONS_H
