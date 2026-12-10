/**
 *    Name:        console_internal.h
 *    Description: what the console's files share (console.h is what the ports see)
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#ifndef SSRIDERS_CONSOLE_INTERNAL_H
#define SSRIDERS_CONSOLE_INTERNAL_H

#include "console.h"
#include "game.h"                /* the decompiled program (src/game.h: its functions, ram.h, support.h) */
#include "ssriders/machine.h"

#include <stdbool.h>
#include <stdint.h>

/* The attract mode's steps (dispatch_attract_step, mode_step's low byte) the console shows */
#define ATTRACT_TITLE       4u      /* the star, SUNSET RIDERS and KONAMI: the menu's screen */
#define ATTRACT_KONAMI      8u      /* the Konami logo, flown in */
#define ATTRACT_AFTER_LOGO  9u      /* the step after it: the attract mode starting over */
#define TITLE_STILL_SCENE   3u      /* the title step's game_scene once its picture is whole */
#define GAME_MODE_ATTRACT   1u
#define GAME_MODE_PLAY      2u

/* The game's scenes in play (game_scene) the console treats apart */
#define SCENE_STAGE         4u      /* the stage: the pause */
#define SCENE_PLAY_ENDED    6u
#define SCENE_END_SCREEN    7u      /* its continues (scene_step 0-2), a button to go on (3-7), the initials (8) */
#define SCENE_BONUS         8u      /* the bonus stage: the pause */

/* What the console shows */
enum
{
	PAGE_PRESENTATION,      /* the Konami logo with the stampede, the ChevimanPorts splash */
	PAGE_ATTRACT,           /* the game's own attract mode, the menu left alone: any button back to it */
	PAGE_MENU,
	PAGE_BOUNTY,            /* BOUNTY HUNT's modes (none yet) */
	PAGE_OPTIONS,
	PAGE_CONTROLS,
	PAGE_VIDEO,
	PAGE_SOUND,
	PAGE_STARTING,          /* ARCADE (or RESTART): the players' buttons pressed on the board until the game starts */
	PAGE_GAME,
	PAGE_COUNT
};

typedef struct
{
	int page;                   /* PAGE_* */
	int line;                   /* the page's chosen line */
	uint32_t frame;             /* frames on this page */
	uint32_t idle;              /* frames on the menu with no input */
	uint32_t actions;           /* ACTION_BIT()s newly pressed, taken by the page's next frame */
	int chooser;                /* the player of the last menu action (0-3) */
	uint8_t starters;           /* PAGE_STARTING: the players who start, a bit each */
	uint8_t players;            /* the players of the game, a bit each: RESTART's */
	uint8_t out;                /* in a game: players with no continues left, who cannot come back */
	uint8_t playing;            /* in a game: the players in it at the last frame (a return is a continue) */
	uint8_t continues_used[CONSOLE_PLAYERS];
	uint8_t join[CONSOLE_PLAYERS];     /* frames left of the button a START puts on the board */
	uint8_t held[CONSOLE_PLAYERS];     /* each player's controls at the last frame */
	int controls_player;        /* PAGE_CONTROLS */
	int controls_waiting;       /* the control waiting for a key, or -1 */
	int controls_settle;        /* frames left without actions after a binding */
	bool controls_defaults;
	bool settings_taken;        /* the game's own settings read (CONSOLE_GAMES_OWN) */
	int stereo_sent;            /* the stereo command sent to the sound board: 0, 1, or -1 before the first */
	bool quitting;              /* QUIT or RESTART: the game ended at its next frame */
	bool restarting;
	bool quit;                  /* EXIT */
	bool arcade_test;
} console_state_t;

extern console_state_t console;

/* console.c */
void console_open_page(int page);
void console_start_game(uint8_t starters);    /* PAGE_STARTING */
void console_apply_settings(void);            /* the settings onto the game (its EEPROM block in RAM) */
void console_attract_step(unsigned step);     /* the attract mode at 'step' (ATTRACT_*, or 0 from its start) */
void console_show_title(void);                /* the game over (if one is on) and the attract's title */
bool console_title_still(void);               /* the title's picture whole: the menu holds it there */

/* presentation.c */
enum
{
	PRESENTATION_GAME,      /* the game's attract step runs too */
	PRESENTATION_HOLD,      /* the game's picture stands */
	PRESENTATION_OVER,      /* it ran to its end: the attract mode follows */
	PRESENTATION_SKIPPED    /* a button: the menu */
};

void presentation_start(void);
int presentation_frame(uint32_t actions);    /* one frame of it: PRESENTATION_* */
void presentation_overlay(console_picture *picture);

/* menu.c */
void menu_frame(uint32_t actions);            /* one frame of the menu's pages (the title behind them) */
void menu_overlay(console_picture *picture);
void menu_pause_overlay(console_picture *picture, int choice);

/* draw.c: x are the board's (from -picture->left to SSRIDERS_VIDEO_WIDTH - 1 + picture->right), y from 0 to
   SSRIDERS_VIDEO_HEIGHT - 1; colours 0x00RRGGBB */
bool draw_load_font(const char *folder);
bool draw_load_splash(const char *folder);    /* chevimanports.bmp */
int draw_text_width(const char *text, int scale);
void draw_text(console_picture *picture, int x, int y, int scale, uint32_t colour, const char *text);
void draw_text_centred(console_picture *picture, int y, int scale, uint32_t colour, const char *text);
void draw_shade(console_picture *picture, int x, int y, int width, int height, int keep);    /* keep 0-256 */
void draw_fill(console_picture *picture, int x, int y, int width, int height, uint32_t colour);
void draw_splash(console_picture *picture, int brightness);    /* 0-256, centred on black */

/* WIDE (console/wide.c; console/stub_wide.c without it) */
void console_wide_menus(void);      /* the menus and the presentation: no WIDE */
void wide_power_on(void);

#endif
