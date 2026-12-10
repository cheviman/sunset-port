/**
 *    Name:        assets_layout.c
 *    Description: the assets' layout: where the bytes the assets give are, region by region; places and lengths
 *                 only, no byte of the ROM
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Empty until ssriders_assets_check --write-layout writes it from the assets folder: with no spans the game loads
 *    that folder, and writes no pack and loads no ROM set.
 */
#include "assets_layout.h"

const apack_layout_region assets_layout[GAME_ASSETS_REGIONS] = {
	{ NULL, 0 },
	{ NULL, 0 },
	{ NULL, 0 },
	{ NULL, 0 },
	{ NULL, 0 },
	{ NULL, 0 },
};
