#include "fur_player.h"

#include <stdio.h>

int fur_player_init(void)
{
    printf("[FurPlayer] Furnace ainda não está habilitado no Linux\n");
    return 0;
}

int fur_player_load(const unsigned char *data, size_t size)
{
    (void)data;
    (void)size;
    return 0;
}

void fur_player_play(void)
{
}

void fur_player_stop(void)
{
}

void fur_player_set_loops(int loops)
{
    (void)loops;
}

void fur_player_fade_in(float seconds)
{
    (void)seconds;
}

void fur_player_stop_fade(float seconds)
{
    (void)seconds;
}

void fur_player_set_channel_volume(int channel, float volume, float duration)
{
    (void)channel; (void)volume; (void)duration;
}

void fur_player_set_volume(float volume, float duration)
{
    (void)volume; (void)duration;
}

void fur_player_shutdown(void)
{
}

const char *fur_player_get_system_names(void)
{
    return "";
}
