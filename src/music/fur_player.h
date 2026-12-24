#ifndef FUR_PLAYER_H
#define FUR_PLAYER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" void fur_player_shutdown(void);
extern "C" const char *fur_player_get_system_names(void);
extern "C" {
#endif

// Inicializa o Furnace e o stream de áudio da Raylib.
int fur_player_init(void);

// Carrega um módulo Furnace a partir da memória.
int fur_player_load(const unsigned char *data, size_t size);

// Inicia a reprodução em loop infinito.
void fur_player_play(void);

// Interrompe a música atual.
void fur_player_stop(void);
void fur_player_set_loops(int loops);
void fur_player_fade_in(float seconds);
void fur_player_stop_fade(float seconds);

// Define o volume externo de um canal lógico.
void fur_player_set_channel_volume(
    int channel,
    float volume,
    float duration
);

// Define o volume geral da saída de áudio.
void fur_player_set_volume(
    float volume,
    float duration
);

// Encerra o player sem fechar o dispositivo de áudio da Raylib.
void fur_player_shutdown(void);

// Nomes dos sistemas (chips) do módulo carregado, ex.:
// "NES (Ricoh 2A03) + Konami VRC6" ou "Yamaha YM2612 (OPN2) + TI SN76489".
// Retorna string estática; vazia se nenhum módulo estiver carregado.
const char *fur_player_get_system_names(void);

#ifdef __cplusplus
}
#endif

#endif
