#include "lupi_music.h"
#include "music/fur_player.h"
#include "lupi_functions.h"   /* switch legado×novo: lupi_firmware_get_version() */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <lua.h>
#include <lauxlib.h>
#include <zlib.h>

#define LUPI_MUSIC_MAX_FILE_SIZE (64 * 1024 * 1024)

static char LupiMusic_GameDir[512] = "";

/*
 * Máscara de canais do Furnace.
 *
 * Dois blocos de 64 bits representam os 128 canais possíveis.
 * low representa os canais 1 a 64.
 * high representa os canais 65 a 128.
 */
typedef struct {
    uint64_t low;
    uint64_t high;
} LupiMusic_ChannelMask;

#define LUPI_MUSIC_MASK_METATABLE "LupiMusic.ChannelMask"
#define LUPI_MUSIC_MAX_CHANNELS 128

static const unsigned char LupiMusic_FurMagic[16] = {
    '-', 'F', 'u', 'r', 'n', 'a', 'c', 'e',
    ' ', 'm', 'o', 'd', 'u', 'l', 'e', '-'
};

static uint16_t LupiMusic_ReadU16(const unsigned char *data)
{
    return (uint16_t)data[0] |
           ((uint16_t)data[1] << 8);
}

static uint32_t LupiMusic_ReadU32(const unsigned char *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

void LupiMusic_SetGameDir(const char *game_dir)
{
    if (!game_dir) {
        LupiMusic_GameDir[0] = '\0';
        return;
    }

    snprintf(
        LupiMusic_GameDir,
        sizeof(LupiMusic_GameDir),
        "%s",
        game_dir
    );
}

/*
 * Lê o arquivo completo para memória.
 */
static unsigned char *LupiMusic_ReadFile(
    const char *path,
    size_t *file_size
)
{
    FILE *file = fopen(path, "rb");

    if (!file) {
        printf("[Lupi_music] ERROR: cannot open file: %s\n", path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long size = ftell(file);

    if (size <= 0 || size > LUPI_MUSIC_MAX_FILE_SIZE) {
        printf("[Lupi_music] ERROR: invalid file size\n");
        fclose(file);
        return NULL;
    }

    rewind(file);

    unsigned char *buffer = malloc((size_t)size);

    if (!buffer) {
        printf("[Lupi_music] ERROR: memory allocation failed\n");
        fclose(file);
        return NULL;
    }

    size_t read_size = fread(buffer, 1, (size_t)size, file);

    fclose(file);

    if (read_size != (size_t)size) {
        printf("[Lupi_music] ERROR: file read failed\n");
        free(buffer);
        return NULL;
    }

    *file_size = read_size;

    return buffer;
}

/*
 * Descomprime arquivos Furnace usando zlib.
 */
static unsigned char *LupiMusic_Decompress(
    const unsigned char *input,
    size_t input_size,
    size_t *output_size
)
{
    z_stream stream;
    memset(&stream, 0, sizeof(stream));

    if (inflateInit(&stream) != Z_OK) {
        printf("[Lupi_music] ERROR: zlib initialization failed\n");
        return NULL;
    }

    size_t capacity = input_size * 4;

    if (capacity < 65536)
        capacity = 65536;

    if (capacity > LUPI_MUSIC_MAX_FILE_SIZE)
        capacity = LUPI_MUSIC_MAX_FILE_SIZE;

    unsigned char *output = malloc(capacity);

    if (!output) {
        inflateEnd(&stream);
        return NULL;
    }

    stream.next_in = (Bytef *)input;
    stream.avail_in = (uInt)input_size;

    int result = Z_OK;

    while (result == Z_OK) {
        if (stream.total_out >= capacity) {
            if (capacity >= LUPI_MUSIC_MAX_FILE_SIZE) {
                printf("[Lupi_music] ERROR: decompressed file too large\n");
                free(output);
                inflateEnd(&stream);
                return NULL;
            }

            size_t new_capacity = capacity * 2;

            if (new_capacity > LUPI_MUSIC_MAX_FILE_SIZE)
                new_capacity = LUPI_MUSIC_MAX_FILE_SIZE;

            unsigned char *new_output = realloc(output, new_capacity);

            if (!new_output) {
                free(output);
                inflateEnd(&stream);
                return NULL;
            }

            output = new_output;
            capacity = new_capacity;
        }

        stream.next_out = output + stream.total_out;
        stream.avail_out = (uInt)(capacity - stream.total_out);

        result = inflate(&stream, Z_NO_FLUSH);
    }

    if (result != Z_STREAM_END) {
        printf("[Lupi_music] ERROR: invalid zlib stream\n");
        free(output);
        inflateEnd(&stream);
        return NULL;
    }

    *output_size = (size_t)stream.total_out;

    inflateEnd(&stream);

    return output;
}

/* Informações resumidas do módulo, para uma única linha de log. */
typedef struct {
    uint16_t version;
    unsigned int chunks;
    unsigned int instruments;
    unsigned int patterns;
} LupiMusic_ModuleInfo;

/* Valida os blocos após INFO e conta chunks/instrumentos/padrões (silencioso). */
static int LupiMusic_ValidateChunks(
    const unsigned char *data,
    size_t size,
    size_t offset,
    LupiMusic_ModuleInfo *info
){
    unsigned int total_count = 0;

    while (offset < size) {
        if (size - offset < 8) {
            printf(
                "[Lupi_music] ERROR: incomplete chunk header at offset %zu\n",
                offset
            );
            return 0;
        }

        const unsigned char *chunk = data + offset;
        uint32_t chunk_size = LupiMusic_ReadU32(chunk + 4);

        if ((size_t)chunk_size > size - offset - 8) {
            printf(
                "[Lupi_music] ERROR: invalid chunk size at offset %zu\n",
                offset
            );
            return 0;
        }

        if (memcmp(chunk, "INS2", 4) == 0) {
            info->instruments++;
        }
        else if (memcmp(chunk, "PATN", 4) == 0) {
            info->patterns++;
        }

        total_count++;
        offset += 8 + (size_t)chunk_size;
    }

    info->chunks = total_count;
    return 1;
}

/* Analisa o cabeçalho Furnace (silencioso; erros continuam verbosos). */
static int LupiMusic_ParseFur(
    const unsigned char *data,
    size_t size,
    LupiMusic_ModuleInfo *info
)
{
    memset(info, 0, sizeof(*info));

    if (size < 32) {
        printf("[Lupi_music] ERROR: file is too small\n");
        return 0;
    }

    if (memcmp(data, LupiMusic_FurMagic, 16) != 0) {
        printf("[Lupi_music] ERROR: invalid Furnace signature\n");
        return 0;
    }

    info->version = LupiMusic_ReadU16(data + 16);
    uint32_t info_pointer = LupiMusic_ReadU32(data + 20);

    if ((size_t)info_pointer > size - 8) {
        printf("[Lupi_music] ERROR: invalid information block pointer\n");
        return 0;
    }

    const unsigned char *info_block = data + info_pointer;

    if (memcmp(info_block, "INFO", 4) != 0) {
        printf("[Lupi_music] ERROR: INFO block not found\n");
        return 0;
    }

    uint32_t info_size = LupiMusic_ReadU32(info_block + 4);

    if ((size_t)info_size > size - (size_t)info_pointer - 8) {
        printf("[Lupi_music] ERROR: invalid information block size\n");
        return 0;
    }

    size_t next_chunk = (size_t)info_pointer + 8 + (size_t)info_size;

    return LupiMusic_ValidateChunks(data, size, next_chunk, info);
}

/*
 * Contrato de release (firmware 0.6.8+):
 *   modo novo:    somente "<base>.las";
 *   modo legado:  "<base>" (releases antigos do codec) e "<base>.fur" (dev).
 * O nome vindo do Lua pode trazer extensão (.fur/.las); ela é removida antes
 * de aplicar a ordem do modo, para que o manifesto antigo e o novo funcionem
 * sem furar o contrato de QUAL arquivo é lido em cada modo.
 */
static void LupiMusic_StripAudioExtension(
    const char *name,
    char *base,
    size_t base_size
)
{
    size_t len = strlen(name);
    const char *dot = strrchr(name, '.');
    const char *slash = strrchr(name, '/');
    /* Só trata como extensão de áudio um ponto após a última barra. */
    if (dot && (!slash || dot > slash) &&
        (strcmp(dot, ".fur") == 0 || strcmp(dot, ".las") == 0)) {
        len = (size_t)(dot - name);
        }
        if (len >= base_size) len = base_size - 1;
        memcpy(base, name, len);
    base[len] = '\0';
}

static int LupiMusic_ResolvePath(
    const char *name,
    char *out,
    size_t out_size
)
{
    char base[512];
    LupiMusic_StripAudioExtension(name, base, sizeof(base));

    if (lupi_firmware_get_version() >= LUPI_FW_0_6_8) {
        /* Modo novo: somente .las */
        snprintf(out, out_size, "%s/%s.las", LupiMusic_GameDir, base);
        FILE *probe = fopen(out, "rb");
        if (probe) { fclose(probe); return 1; }
        return 0;
    }

    /* Modo legado: release antigo sem extensão, depois .fur de dev. */
    snprintf(out, out_size, "%s/%s", LupiMusic_GameDir, base);
    FILE *probe = fopen(out, "rb");
    if (probe) { fclose(probe); return 1; }
    snprintf(out, out_size, "%s/%s.fur", LupiMusic_GameDir, base);
    probe = fopen(out, "rb");
    if (probe) { fclose(probe); return 1; }
    return 0;
}

static int LupiMusic_Start(lua_State *L, int loops){
  const char *name = luaL_checkstring(L, 1);
  lua_Number fade = luaL_optnumber(L, 2, 0.0);
  if (!isfinite((double)fade) || fade < 0.0) {
    return luaL_argerror(L, 2, "fade deve ser um numero finito nao negativo");
  }
  if (fade > 10.0) fade = 10.0;
  char path[1024];
    if (!LupiMusic_ResolvePath(name, path, sizeof(path))) {
        const bool novo =
        (lupi_firmware_get_version() >= LUPI_FW_0_6_8);
        printf(
            "[Lupi_music] ERROR: musica nao encontrada: %s | modo %s | tentados: %s\n",
            name,
            novo ? "novo" : "legado",
            novo ? "<nome>.las" : "<nome> e <nome>.fur"
        );
        return 0;
    }
    size_t file_size = 0;
    unsigned char *file_data = LupiMusic_ReadFile(path, &file_size);
    if (!file_data)
        return 0;

    unsigned char *fur_data = file_data;
    size_t fur_size = file_size;
    int compressed = 0;

    /* Se não começa com a assinatura Furnace, está comprimido em zlib. */
    if (file_size < 16 ||
        memcmp(file_data, LupiMusic_FurMagic, 16) != 0) {
        compressed = 1;
    fur_data = LupiMusic_Decompress(file_data, file_size, &fur_size);
    free(file_data);
    if (!fur_data)
        return 0;
        }

        LupiMusic_ModuleInfo info;
    if (!LupiMusic_ParseFur(fur_data, fur_size, &info)) {
        printf(
            "[Lupi_music] WARNING: parser auxiliar encontrou inconsistencias em %s\n",
            path
        );
    }

    if (!fur_player_init()) {
        printf("[Lupi_music] ERROR: Furnace initialization failed\n");
        free(fur_data);
        return 0;
    }

    if (!fur_player_load(fur_data, fur_size)) {
        printf("[Lupi_music] ERROR: Furnace load failed: %s\n", path);
        free(fur_data);
        return 0;
    }

    free(fur_data);
    fur_player_set_loops(loops);
    if (fade > 0.0) fur_player_fade_in((float)fade);
    fur_player_play();

    /* Uma única linha por música, com o arquivo resolvido (.las no modo novo). */
    printf(
        "[Lupi_music] OK %s | %s | Furnace v%u | %u padroes | %u instrumentos | %s\n",
        path,
        fur_player_get_system_names(),
           (unsigned int)info.version,
           info.patterns,
           info.instruments,
           compressed ? "zlib" : "raw"
    );

    return 0;
}

/** music.play(nome [, fade]) — toca 1x, sem loop.
 *  Furnace: setLoops(0/-1)=infinito; setLoops(1)=toca 1x e para no fim. */
static int LupiMusic_Play(lua_State *L){
    return LupiMusic_Start(L, 1);
}

/** music.loop(nome [, fade]) — loop infinito. */
static int LupiMusic_Loop(lua_State *L){
    return LupiMusic_Start(L, -1);
}

/*
 * music.stop()
 */
static int LupiMusic_Stop(lua_State *L){
  lua_Number fade = luaL_optnumber(L, 1, 0.0);
  if (!isfinite((double)fade) || fade < 0.0) {
    return luaL_argerror(L, 1, "fade deve ser um numero finito nao negativo");
  }
  if (fade > 10.0) fade = 10.0;
  fur_player_stop_fade((float)fade);
  printf("[Lupi_music] music.stop(fade=%.3f)\n", (double)fade);
  return 0;
}

/*
 * Combina duas máscaras de canais usando o operador | do Lua.
 */
static int LupiMusic_MaskOr(lua_State *L)
{
    LupiMusic_ChannelMask *a =
    (LupiMusic_ChannelMask *)luaL_testudata(
        L,
        1,
        LUPI_MUSIC_MASK_METATABLE
    );

    LupiMusic_ChannelMask *b =
    (LupiMusic_ChannelMask *)luaL_testudata(
        L,
        2,
        LUPI_MUSIC_MASK_METATABLE
    );

    if (!a || !b) {
        return luaL_error(
            L,
            "operador | exige duas mascaras de canais"
        );
    }

    LupiMusic_ChannelMask *result =
    (LupiMusic_ChannelMask *)lua_newuserdatauv(
        L,
        sizeof(LupiMusic_ChannelMask),
                                               0
    );

    result->low = a->low | b->low;
    result->high = a->high | b->high;

    luaL_setmetatable(L, LUPI_MUSIC_MASK_METATABLE);

    return 1;
}

/*
 * Registra o tipo userdata utilizado pelas máscaras.
 */
static void LupiMusic_RegisterMaskMetatable(lua_State *L)
{
    if (luaL_newmetatable(L, LUPI_MUSIC_MASK_METATABLE)) {
        lua_pushcfunction(L, LupiMusic_MaskOr);
        lua_setfield(L, -2, "__bor");

        lua_pushstring(L, "ChannelMask");
        lua_setfield(L, -2, "__name");
    }

    lua_pop(L, 1);
}

/*
 * Cria e coloca uma máscara na pilha Lua.
 */
static void LupiMusic_PushMask(
    lua_State *L,
    uint64_t low,
    uint64_t high
)
{
    LupiMusic_ChannelMask *mask =
    (LupiMusic_ChannelMask *)lua_newuserdatauv(
        L,
        sizeof(LupiMusic_ChannelMask),
                                               0
    );

    mask->low = low;
    mask->high = high;

    luaL_setmetatable(L, LUPI_MUSIC_MASK_METATABLE);
}

/*
 * Registra CH_1 até CH_128 e CH_ALL como globais Lua.
 */
static void LupiMusic_RegisterChannelConstants(lua_State *L)
{
    char name[24];

    for (int channel = 1;
         channel <= LUPI_MUSIC_MAX_CHANNELS;
    channel++) {

        uint64_t low = 0;
        uint64_t high = 0;

        if (channel <= 64) {
            low = UINT64_C(1) << (channel - 1);
        } else {
            high = UINT64_C(1) << (channel - 65);
        }

        snprintf(
            name,
            sizeof(name),
                 "CH_%d",
                 channel
        );

        LupiMusic_PushMask(L, low, high);
        lua_setglobal(L, name);
    }

    LupiMusic_PushMask(
        L,
        UINT64_MAX,
        UINT64_MAX
    );

    lua_setglobal(L, "CH_ALL");
}

/*
 * music.volume(volume, duracao)
 * music.volume(volume, mascara, duracao)
 *
 * Sem mascara: controla o volume geral.
 * Com mascara: controla os canais selecionados.
 */
static int LupiMusic_Volume(lua_State *L)
{
    lua_Number volume = luaL_checknumber(L, 1);

    LupiMusic_ChannelMask *mask =
        (LupiMusic_ChannelMask *)luaL_testudata(
            L,
            2,
            LUPI_MUSIC_MASK_METATABLE
        );

    lua_Number duration;

    if (!isfinite((double)volume) ||
        volume < 0.0 ||
        volume > 1.0) {

        return luaL_argerror(
            L,
            1,
            "volume deve estar entre 0.0 e 1.0"
        );
    }

    if (!mask) {

        duration = luaL_optnumber(L, 2, 0.05);
        if (!isfinite((double)duration)||duration < 0.0) {
            return luaL_argerror(L,2,"duracao deve ser um numero finito nao negativo");
        }
        if (duration > 10.0) duration = 10.0;
        fur_player_set_volume((float)volume,(float)duration);

        return 0;
    }

    duration = luaL_optnumber(L, 3, 0.05);
    if (!isfinite((double)duration)||duration < 0.0) {
        return luaL_argerror(L,3,"duracao deve ser um numero finito nao negativo");
    }
    if (duration > 10.0) duration = 10.0;

    for (int channel = 0;
         channel < LUPI_MUSIC_MAX_CHANNELS;
         channel++) {

        int selected;

        if (channel < 64) {
            selected =
                (mask->low & (UINT64_C(1) << channel)) != 0;
        } else {
            selected =
                (mask->high &
                 (UINT64_C(1) << (channel - 64))) != 0;
        }

        if (selected) {
            fur_player_set_channel_volume(
                channel,
                (float)volume,
                (float)duration
            );
        }
    }

    return 0;
}

static const luaL_Reg LupiMusic_Lib[] = {
    {"play", LupiMusic_Play},
    {"loop", LupiMusic_Loop},
    {"stop", LupiMusic_Stop},
    {"volume", LupiMusic_Volume},
    {NULL, NULL}
};

int LupiMusic_Register(lua_State *L)
{
    LupiMusic_RegisterMaskMetatable(L);

    luaL_newlib(L, LupiMusic_Lib);
    lua_setglobal(L, "music");

    LupiMusic_RegisterChannelConstants(L);

    return 0;
}
