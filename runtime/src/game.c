/**
 *    Name:        game.c
 *    Description: the game as the ports run it: the board with the assets in place of the ROM set, and the
 *                 decompiled program on it
 *    Version:     0.3.0
 *    Created:     30-11-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "game/game.h"

#include "game/assets.h"
#include "game/data.h"
#include "ssriders/machine.h"
#include "ssriders/program.h"
#include "ssriders/sound_board.h"

static bool g_sound;
static uint8_t g_sound_given[GAME_SOUND_SIZE];    /* the bytes of the sound program the assets give: its data */

/* The sound program's data byte at a place, where the assets give one (NULL in its code: the program stops) */
static const uint8_t *sound_data(uint32_t place)
{
	return place < GAME_SOUND_SIZE && g_sound_given[place] ? &game_sound[place] : NULL;
}

/* Where the game loads its assets into; the program's data is kept as its pieces only (assets_data_at) */
static const game_assets_memory g_into[GAME_ASSETS_REGIONS] = {
	{ NULL, NULL }, { game_sound, g_sound_given }, { game_tiles, NULL }, { game_sprites, NULL },
	{ game_samples, NULL }, { game_eeprom, NULL } };

const char *game_load(const char *assets)
{
	const char *problem = game_assets_is_pack(assets) ? game_assets_pack_load_into(assets, g_into)
		: game_assets_load_into(assets, g_into);

	if (!problem)
		ssriders_sound_data = sound_data;
	return problem;
}

const char *game_load_rom_set(const char *source)
{
	const char *problem = game_assets_rom_set_load_into(source, g_into);

	if (!problem)
		ssriders_sound_data = sound_data;
	return problem;
}

const char *game_reset(bool service, bool sound)
{
	const char *problem;

	ssriders_reset();
	if (service)
		ssriders_board.test_switch = 0;
	g_sound = sound;
	if (sound)
	{
		if ((problem = ssriders_sound_init()) != NULL)
			return problem;
		ssriders_sound_attach();
	}
	return program_reset();
}

void game_end_frame(void)
{
	if (g_sound)
		ssriders_sound_end_frame(ssriders_board.cycles);
}
