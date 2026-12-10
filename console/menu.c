/**
 *    Name:        menu.c
 *    Description: the console version's menus over the attract mode's title (ARCADE, BOUNTY HUNT, MULTIPLAYER,
 *                 OPTIONS, KONAMI CODE, EXIT; OPTIONS' CONTROLS, VIDEO and SOUND) and the pause's
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    BOUNTY HUNT's modes and MULTIPLAYER are entries that do nothing yet (console/PLAN.md 1, 11, 13, 14, 16). The
 *    menu is a centred list; the pages under it have each line's name on the left and its value on the right, which
 *    LEFT and RIGHT change in place, round and round (as OutRunners'). KONAMI CODE's line shows once the code has
 *    been entered on the menu (console/konami.c).
 */
#include "console_internal.h"

#include <stdio.h>

#define IDLE_MOST        1775u    /* frames on the menu, half a minute, before the attract mode plays */
#define WAITING_MOST     300u     /* frames CONTROLS waits for a key */

#define MENU_Y           98       /* under the title's SUNSET RIDERS, over its KONAMI */
#define LINE_HEIGHT      14    /* the game's letters are 8 tall */
#define NAME_X           48    /* a page's names from here, its values to as far from the right */
#define CONTROLS_Y       36    /* the player's line */
#define CONTROL_ROWS_Y   52    /* the controls' lines, as tall as the window's pictures of keys and buttons */
#define CONTROL_ROW      16
#define CONTROLS_KEY_X   128
#define SIGNATURE_Y      215   /* under the title's KONAMI, level with its copyright line */
#define SIGNATURE_COLOUR 0xD0D0D0u
#define RIDERS           4     /* Steve, Billy, Bob, Cormano */
/* SOUND TEST's: the sound program's effects (commands 01-71, effects.txt: FM and PCM, the riders' voices among them)
   and its songs (80-98, music.txt; 93 the attract's); 00 stops everything */
#define EFFECTS          0x71
#define SONG_FIRST       0x80
#define SONGS            25
#define SONG_ATTRACT     0x93
#define SOUND_STOP_ALL   0x00u
#define CONTROLS_END_Y   (CONTROL_ROWS_Y + CONTROLS * CONTROL_ROW + 2)    /* AUTO SHOOT, under the controls */

#define PRESSED(actions, action)   (((actions) & ACTION_BIT(action)) != 0u)

/* The pages' lines (their order is the screen's). SSRIDERS_SYSTEM_EXIT (a device whose system leaves the game: the
   Switch, a phone): no EXIT */
#ifdef SSRIDERS_SYSTEM_EXIT
enum { MENU_ARCADE, MENU_BOUNTY, MENU_MULTIPLAYER, MENU_OPTIONS, MENU_KONAMI, MENU_ITEMS, MENU_EXIT = 100 };
#else
enum { MENU_ARCADE, MENU_BOUNTY, MENU_MULTIPLAYER, MENU_OPTIONS, MENU_KONAMI, MENU_EXIT, MENU_ITEMS };
#endif
enum { KONAMI_STAGE, KONAMI_LIVES, KONAMI_INVINCIBLE, KONAMI_ONE_SHOT, KONAMI_RIDER, KONAMI_START, KONAMI_BACK,
	KONAMI_ITEMS };
/* BOUNTY HUNT's modes, each in its place for when it is made */
enum { BOUNTY_FREE_PLAY, BOUNTY_BOSS_RUSH, BOUNTY_BONUS_STAGES, BOUNTY_LONE_RIDER, BOUNTY_BACK, BOUNTY_ITEMS };
enum { OPTIONS_CONTROLS, OPTIONS_DIFFICULTY, OPTIONS_LIVES, OPTIONS_CONTINUES, OPTIONS_VIDEO, OPTIONS_SOUND,
	OPTIONS_COINS, OPTIONS_BACK, OPTIONS_ITEMS };
/* CONTROLS: the player, a line a control, AUTO SHOOT, DEFAULTS and BACK */
enum { CONTROLS_PLAYER_LINE, CONTROLS_FIRST, CONTROLS_AUTO = CONTROLS_FIRST + CONTROLS, CONTROLS_DEFAULTS,
	CONTROLS_BACK, CONTROLS_ITEMS };
enum { VIDEO_WINDOW, VIDEO_FULL_SCREEN, VIDEO_PIXELS, VIDEO_INTEGER_SCALE, VIDEO_WIDE, VIDEO_VSYNC, VIDEO_FPS,
	VIDEO_SCREEN, VIDEO_BACK, VIDEO_ITEMS };
enum { SOUND_DEMO, SOUND_VOLUME, SOUND_OUTPUT, SOUND_TEST, SOUND_BACK, SOUND_ITEMS };
enum { TEST_MUSIC, TEST_EFFECT, TEST_STOP, TEST_BACK, TEST_ITEMS };

#ifdef SSRIDERS_SYSTEM_EXIT
static const char *const menu_items[MENU_ITEMS] = { "ARCADE", "BOUNTY HUNT", "MULTIPLAYER", "OPTIONS",
	"KONAMI CODE" };
#else
static const char *const menu_items[MENU_ITEMS] = { "ARCADE", "BOUNTY HUNT", "MULTIPLAYER", "OPTIONS",
	"KONAMI CODE", "EXIT" };
#endif
static const char *const wide_names[WIDE_KINDS] = { "OFF", "16:9", "20:9", "16:10", "AUTO" };
static const int wide_order[WIDE_KINDS] = { WIDE_AUTO, WIDE_OFF, WIDE_16_10, WIDE_16_9, WIDE_20_9 };    /* (VIDEO's) */
static int test_song, test_effect = MOVE_SOUND - 1;    /* SOUND TEST's: from SONG_FIRST, from command 01 */
static const char *const bounty_items[BOUNTY_ITEMS] = { "FREE PLAY", "BOSS RUSH", "BONUS STAGES", "LONE RIDER",
	"BACK" };
static const char *const control_names[CONTROLS] = { "UP", "DOWN", "LEFT", "RIGHT", "SHOOT", "JUMP", "START",
	"COIN" };
static const char *const pause_items[CONSOLE_PAUSE_ITEMS] = { "CONTINUE", "RESTART", "QUIT GAME" };

/* The menu's lines: its entries, KONAMI CODE's only once the code has been entered */
static int menu_lines(void)
{
	return console_settings.konami_code ? MENU_ITEMS : MENU_ITEMS - 1;
}

/* The entry on the menu's line */
static int menu_item(int line)
{
	return !console_settings.konami_code && line >= MENU_KONAMI ? line + 1 : line;
}

static int page_items(int page)
{
	switch (page)
	{
	case PAGE_MENU:
		return menu_lines();
	case PAGE_KONAMI:
		return KONAMI_ITEMS;
	case PAGE_SOUND_TEST:
		return TEST_ITEMS;
	case PAGE_BOUNTY:
		return BOUNTY_ITEMS;
	case PAGE_OPTIONS:
		return OPTIONS_ITEMS;
	case PAGE_CONTROLS:
		return CONTROLS_ITEMS;
	case PAGE_VIDEO:
		return VIDEO_ITEMS;
	default:
		return SOUND_ITEMS;
	}
}

/* 'value' a step 'by' further, round from 'high' to 'low' */
static int step(int value, int by, int low, int high)
{
	value += by;
	if (value < low)
		return high;
	return value > high ? low : value;
}

static void back_to(int page, int line)
{
	console_open_page(page);
	console.line = line;
}

static void changed(void)
{
	console_settings.changed = true;
	console_apply_settings();
}

static void menu_page(bool picked)
{
	if (!picked)
		return;
	switch (menu_item(console.line))
	{
	case MENU_ARCADE:
		console.konami = false;
		riders_open(console.chooser);
		break;
	case MENU_KONAMI:
		console_open_page(PAGE_KONAMI);
		break;
	case MENU_BOUNTY:
		console_open_page(PAGE_BOUNTY);
		break;
	case MENU_OPTIONS:
		console_open_page(PAGE_OPTIONS);
		break;
	case MENU_EXIT:
		console.quit = true;
		break;
	default:    /* MULTIPLAYER: not yet */
		break;
	}
}

static void options_page(int by, bool picked)
{
	const int move = by ? by : picked ? 1 : 0;

	switch (console.line)
	{
	case OPTIONS_CONTROLS:
		if (picked)
			console_open_page(PAGE_CONTROLS);
		return;
	case OPTIONS_VIDEO:
		if (picked)
			console_open_page(PAGE_VIDEO);
		return;
	case OPTIONS_SOUND:
		if (picked)
			console_open_page(PAGE_SOUND);
		return;
	case OPTIONS_BACK:
		if (picked)
			back_to(PAGE_MENU, MENU_OPTIONS);
		return;
	default:
		break;
	}
	if (!move)
		return;
	if (console.line == OPTIONS_DIFFICULTY)
		console_settings.difficulty = step(console_settings.difficulty, move, 0, 7);
	else if (console.line == OPTIONS_LIVES)
		console_settings.lives = step(console_settings.lives, move, 1, 9);
	else if (console.line == OPTIONS_COINS)
		console_settings.coins = console_settings.coins == COINS_INSERT ? COINS_UNLIMITED : COINS_INSERT;
	else
		console_settings.continues = step(console_settings.continues, move, 0, CONSOLE_CONTINUES_UNLIMITED);
	changed();
}

static void controls_page(int by, bool picked)
{
	if (console.line == CONTROLS_PLAYER_LINE)
	{
		const int move = by ? by : picked ? 1 : 0;

		console.controls_player = step(console.controls_player, move, 0, CONTROL_PLAYERS - 1);
	}
	else if (console.line == CONTROLS_AUTO)
	{
		if (by || picked)
		{
			console_settings.auto_shoot[console.controls_player] ^= true;
			console_settings.changed = true;
		}
	}
	else if (!picked)
		return;
	else if (console.line == CONTROLS_DEFAULTS)
	{
		console.controls_defaults = true;
		console_settings.auto_shoot[console.controls_player] = false;
		console_settings.changed = true;
	}
	else if (console.line == CONTROLS_BACK)
		back_to(PAGE_OPTIONS, OPTIONS_CONTROLS);
	else
	{
		console.controls_waiting = console.line - CONTROLS_FIRST;
		console.frame = 0u;
	}
}

static void video_page(int by, bool picked)
{
	console_settings_t *const settings = &console_settings;
	const int move = by ? by : picked ? 1 : 0;

	if (console.line == VIDEO_BACK)
	{
		if (picked)
			back_to(PAGE_OPTIONS, OPTIONS_VIDEO);
		return;
	}
	if (!move)
		return;
	switch (console.line)
	{
	case VIDEO_WINDOW:
		settings->window_scale = step(settings->window_scale, move, 1, 6);
		break;
	case VIDEO_FULL_SCREEN:
		settings->full_screen = !settings->full_screen;
		break;
	case VIDEO_PIXELS:
		settings->pixels = step(settings->pixels, move, 0, PIXELS_KINDS - 1);
		break;
	case VIDEO_INTEGER_SCALE:
		settings->integer_scale = !settings->integer_scale;
		break;
	case VIDEO_WIDE:
	{
		int at = 0;

		while (at < WIDE_KINDS - 1 && wide_order[at] != settings->wide)
			at++;
		settings->wide = wide_order[step(at, move, 0, WIDE_KINDS - 1)];
		break;
	}
	case VIDEO_VSYNC:
		settings->vsync = !settings->vsync;
		break;
	case VIDEO_FPS:
		settings->fps = !settings->fps;
		break;
	default:
		settings->flipped_screen = !settings->flipped_screen;
		break;
	}
	changed();
}

static void sound_page(int by, bool picked)
{
	const int move = by ? by : picked ? 1 : 0;

	if (console.line == SOUND_BACK)
	{
		if (picked)
			back_to(PAGE_OPTIONS, OPTIONS_SOUND);
		return;
	}
	if (console.line == SOUND_TEST)
	{
		if (picked)
			console_open_page(PAGE_SOUND_TEST);
		return;
	}
	if (!move)
		return;
	if (console.line == SOUND_DEMO)
		console_settings.demo_sound = !console_settings.demo_sound;
	else if (console.line == SOUND_VOLUME)
		console_settings.volume = step(console_settings.volume, move, 0, 10);
	else
		console_settings.stereo = !console_settings.stereo;
	changed();
}

/* SOUND TEST: LEFT and RIGHT choose a song or an effect, SHOOT plays it (a song after silence); STOP silences it all,
   as leaving the page does */
static void sound_test_page(int by, bool picked)
{
	switch (console.line)
	{
	case TEST_MUSIC:
		test_song = step(test_song, by, 0, SONGS - 1);
		if (picked)
		{
			enqueue_sound_byte(SOUND_STOP_ALL);
			enqueue_sound_byte((uint8_t)(SONG_FIRST + test_song));
		}
		break;
	case TEST_EFFECT:
		test_effect = step(test_effect, by, 0, EFFECTS - 1);
		if (picked)
			enqueue_sound_byte((uint8_t)(1 + test_effect));
		break;
	case TEST_STOP:
		if (picked)
			enqueue_sound_byte(SOUND_STOP_ALL);
		break;
	default:
		if (picked)
		{
			enqueue_sound_byte(SOUND_STOP_ALL);
			back_to(PAGE_SOUND, SOUND_TEST);
		}
		break;
	}
}

/* LEFT and RIGHT (or SHOOT) change a line's value; START, or SHOOT on START, starts the page's game */
static void konami_page(int by, bool picked, bool started)
{
	const int move = by ? by : picked ? 1 : 0;

	if (started || (picked && console.line == KONAMI_START))
	{
		console.konami = true;
		riders_open(console.chooser);
		return;
	}
	if (console.line == KONAMI_BACK)
	{
		if (picked)
			back_to(PAGE_MENU, MENU_KONAMI);
		return;
	}
	if (!move)
		return;
	switch (console.line)
	{
	case KONAMI_STAGE:
		console.konami_stage = step(console.konami_stage, move, 0, KONAMI_STAGES - 1);
		break;
	case KONAMI_LIVES:
		console.infinite_lives = !console.infinite_lives;
		break;
	case KONAMI_INVINCIBLE:
		console.invincible = !console.invincible;
		break;
	case KONAMI_ONE_SHOT:
		console.one_shot = !console.one_shot;
		break;
	case KONAMI_RIDER:
		console.same_rider = step(console.same_rider, move, 0, RIDERS);
		break;
	default:
		break;
	}
}

/* What the pages' values are, to hear one change */
static uint32_t menu_values(void)
{
	const uint8_t *bytes = (const uint8_t *)&console_settings;
	const int values[] = { console.konami_stage, console.infinite_lives, console.invincible, console.one_shot,
		console.same_rider, console.controls_player };
	uint32_t hash = 2166136261u;

	for (size_t at = 0; at < sizeof(console_settings); at++)
		hash = (hash ^ bytes[at]) * 16777619u;
	for (size_t at = 0; at < sizeof(values) / sizeof(values[0]); at++)
		hash = (hash ^ (uint32_t)values[at]) * 16777619u;
	return hash;
}

static void menu_actions_frame(uint32_t actions);

/* A frame of the menus: MOVE_SOUND as their line or a value changes, none on SOUND TEST, which it would cut */
void menu_frame(uint32_t actions)
{
	const int page = console.page, line = console.line;
	const uint32_t values = menu_values();

	menu_actions_frame(actions);
	if (page != PAGE_SOUND_TEST && console.page == page && (console.line != line || menu_values() != values))
		enqueue_sound_byte(MOVE_SOUND);
}

void menu_return(void)
{
	back_to(PAGE_MENU, console.konami ? MENU_KONAMI : MENU_ARCADE);
	console_show_title();
}

static void menu_actions_frame(uint32_t actions)
{
	const int by = PRESSED(actions, ACTION_LEFT) ? -1 : PRESSED(actions, ACTION_RIGHT) ? 1 : 0;
	const bool picked = PRESSED(actions, ACTION_ACCEPT) || PRESSED(actions, ACTION_START);
	const int items = page_items(console.page);

	console_wide_menus();
	if (console.controls_settle > 0)
	{
		console.controls_settle--;
		return;
	}
	console.idle = actions ? 0u : console.idle + 1u;
	if (console.page == PAGE_MENU && console.idle > IDLE_MOST)
	{
		console_open_page(PAGE_ATTRACT);
		console_attract_step(0u);
		return;
	}
	if (console.page == PAGE_CONTROLS && console.controls_waiting >= 0)
	{
		if (console.frame > WAITING_MOST)
			console.controls_waiting = -1;
		return;
	}
	if (console.page == PAGE_MENU && konami_code_entered(actions))
	{
		konami_unlock();
		console_open_page(PAGE_KONAMI);
		return;    /* (its last press picks nothing) */
	}
	if (PRESSED(actions, ACTION_BACK))
	{
		if (console.page == PAGE_BOUNTY)
			back_to(PAGE_MENU, MENU_BOUNTY);
		else if (console.page == PAGE_KONAMI)
			back_to(PAGE_MENU, MENU_KONAMI);
		else if (console.page == PAGE_SOUND_TEST)
		{
			enqueue_sound_byte(SOUND_STOP_ALL);
			back_to(PAGE_SOUND, SOUND_TEST);
		}
		else if (console.page == PAGE_OPTIONS)
			back_to(PAGE_MENU, MENU_OPTIONS);
		else if (console.page == PAGE_CONTROLS)
			back_to(PAGE_OPTIONS, OPTIONS_CONTROLS);
		else if (console.page == PAGE_VIDEO)
			back_to(PAGE_OPTIONS, OPTIONS_VIDEO);
		else if (console.page == PAGE_SOUND)
			back_to(PAGE_OPTIONS, OPTIONS_SOUND);
		return;
	}
	if (PRESSED(actions, ACTION_UP))
		console.line = step(console.line, -1, 0, items - 1);
	if (PRESSED(actions, ACTION_DOWN))
		console.line = step(console.line, 1, 0, items - 1);
	switch (console.page)
	{
	case PAGE_MENU:
		menu_page(picked);
		break;
	case PAGE_BOUNTY:    /* (its modes: not yet) */
		if (picked && console.line == BOUNTY_BACK)
			back_to(PAGE_MENU, MENU_BOUNTY);
		break;
	case PAGE_KONAMI:
		konami_page(by, PRESSED(actions, ACTION_ACCEPT), PRESSED(actions, ACTION_START));
		break;
	case PAGE_SOUND_TEST:
		sound_test_page(by, picked);
		break;
	case PAGE_OPTIONS:
		options_page(by, picked);
		break;
	case PAGE_CONTROLS:
		controls_page(by, picked);
		break;
	case PAGE_VIDEO:
		video_page(by, picked);
		break;
	default:
		sound_page(by, picked);
		break;
	}
}

/* ---- the picture ---- */

bool console_controls_place(int control, int *x, int *y)
{
	if (console.page != PAGE_CONTROLS || control < 0 || control >= CONTROLS)
		return false;
	*x = CONTROLS_KEY_X;
	*y = CONTROL_ROWS_Y + control * CONTROL_ROW;
	return true;
}

void console_text(console_picture *picture, int x, int y, const char *text)
{
	draw_text(picture, x, y, 1, INK_WHITE, text);
}

static void dim(console_picture *picture, int y, int height, int keep)
{
	draw_shade(picture, -picture->left, y, picture->left + SSRIDERS_VIDEO_WIDTH + picture->right, height, keep);
}

/* a line of the centred lists (the menu, BOUNTY HUNT) */
static void centred_line(console_picture *picture, int top, int line, const char *text, bool off)
{
	const uint32_t ink = line == console.line ? INK_GOLD : off ? INK_OFF : INK_WHITE;

	draw_text_centred(picture, top + line * LINE_HEIGHT, 1, ink, text);
}

/* a page's line with no value: its name on the left */
static void line_text(console_picture *picture, int top, int row, int line, const char *text)
{
	draw_text(picture, NAME_X, top + row * LINE_HEIGHT, 1, line == console.line ? INK_GOLD : INK_WHITE, text);
}

/* a setting's line: its name on the left, its value on the right as LEFT and RIGHT change it */
static void value_line(console_picture *picture, int top, int row, int line, const char *name, const char *value)
{
	const bool chosen = line == console.line;
	const int y = top + row * LINE_HEIGHT;
	char text[64];

	line_text(picture, top, row, line, name);
	snprintf(text, sizeof(text), "< %s >", value);
	draw_text(picture, SSRIDERS_VIDEO_WIDTH - NAME_X - draw_text_width(text, 1), y, 1, chosen ? INK_GOLD : INK_BLUE,
		text);
}

static const char *on_off(bool on)
{
	return on ? "ON" : "OFF";
}

static void options_overlay(console_picture *picture)
{
	static const char *const difficulties[8] = { "1 EASIEST", "2", "3", "4", "5", "6", "7", "8 HARDEST" };
	const int top = 64;
	char text[16];

	draw_text_centred(picture, 40, 2, INK_HEADING, "OPTIONS");
	line_text(picture, top, OPTIONS_CONTROLS, OPTIONS_CONTROLS, "CONTROLS");
	value_line(picture, top, OPTIONS_DIFFICULTY, OPTIONS_DIFFICULTY, "DIFFICULTY",
		difficulties[console_settings.difficulty & 7]);
	snprintf(text, sizeof(text), "%d", console_settings.lives);
	value_line(picture, top, OPTIONS_LIVES, OPTIONS_LIVES, "LIVES", text);
	snprintf(text, sizeof(text), "%d", console_settings.continues);
	value_line(picture, top, OPTIONS_CONTINUES, OPTIONS_CONTINUES, "CONTINUES",
		console_settings.continues >= CONSOLE_CONTINUES_UNLIMITED ? "UNLIMITED" : text);
	line_text(picture, top, OPTIONS_VIDEO, OPTIONS_VIDEO, "VIDEO");
	line_text(picture, top, OPTIONS_SOUND, OPTIONS_SOUND, "SOUND");
	value_line(picture, top, OPTIONS_COINS, OPTIONS_COINS, "COINS",
		console_settings.coins == COINS_INSERT ? "INSERT" : "UNLIMITED");
	line_text(picture, top, OPTIONS_BACK + 1, OPTIONS_BACK, "BACK");
}

static void controls_overlay(console_picture *picture)
{
	char text[16];

	draw_text_centred(picture, 14, 2, INK_HEADING, "CONTROLS");
	snprintf(text, sizeof(text), "%d", console.controls_player + 1);
	value_line(picture, CONTROLS_Y, CONTROLS_PLAYER_LINE, CONTROLS_PLAYER_LINE, "PLAYER", text);
	for (int control = 0; control < CONTROLS; control++)
	{
		/* (a name level with the middle of its pictures) */
		const int y = CONTROL_ROWS_Y + control * CONTROL_ROW;

		line_text(picture, y + 4, 0, CONTROLS_FIRST + control, control_names[control]);
		/* (the bound keys and buttons: the window's, console_controls_place) */
		if (console.controls_waiting == control)
			draw_text(picture, CONTROLS_KEY_X, y + 4, 1, INK_GOLD, "PRESS...");
	}
	value_line(picture, CONTROLS_END_Y, 0, CONTROLS_AUTO, "AUTO SHOOT",
		on_off(console_settings.auto_shoot[console.controls_player]));
	line_text(picture, CONTROLS_END_Y, 1, CONTROLS_DEFAULTS, "DEFAULTS");
	line_text(picture, CONTROLS_END_Y + 4, 2, CONTROLS_BACK, "BACK");
}

static void video_overlay(console_picture *picture)
{
	static const char *const pixels[PIXELS_KINDS] = { "SHARP", "SMOOTH", "BILINEAR", "CRT" };
	const console_settings_t *settings = &console_settings;
	const int top = 52;
	char text[16];

	draw_text_centred(picture, 24, 2, INK_HEADING, "VIDEO");
	snprintf(text, sizeof(text), "X%d", settings->window_scale);
	value_line(picture, top, VIDEO_WINDOW, VIDEO_WINDOW, "WINDOW", text);
	value_line(picture, top, VIDEO_FULL_SCREEN, VIDEO_FULL_SCREEN, "FULL SCREEN", on_off(settings->full_screen));
	value_line(picture, top, VIDEO_PIXELS, VIDEO_PIXELS, "PIXELS", pixels[settings->pixels]);
	value_line(picture, top, VIDEO_INTEGER_SCALE, VIDEO_INTEGER_SCALE, "INTEGER SCALE",
		on_off(settings->integer_scale));
	if (settings->wide == WIDE_AUTO)
		snprintf(text, sizeof(text), "AUTO %s", wide_names[console_wide_in_effect()]);    /* (the screen's shape's) */
	else
		snprintf(text, sizeof(text), "%s", wide_names[settings->wide]);
	value_line(picture, top, VIDEO_WIDE, VIDEO_WIDE, "WIDE", text);
	value_line(picture, top, VIDEO_VSYNC, VIDEO_VSYNC, "VSYNC", on_off(settings->vsync));
	value_line(picture, top, VIDEO_FPS, VIDEO_FPS, "FPS", on_off(settings->fps));
	value_line(picture, top, VIDEO_SCREEN, VIDEO_SCREEN, "SCREEN",
		settings->flipped_screen ? "UPSIDE DOWN" : "NORMAL");
	line_text(picture, top, VIDEO_BACK + 1, VIDEO_BACK, "BACK");
}

static void sound_overlay(console_picture *picture)
{
	const int top = 80;
	char text[16];

	draw_text_centred(picture, 48, 2, INK_HEADING, "SOUND");
	value_line(picture, top, SOUND_DEMO, SOUND_DEMO, "DEMO SOUND", on_off(console_settings.demo_sound));
	snprintf(text, sizeof(text), "%d", console_settings.volume);
	value_line(picture, top, SOUND_VOLUME, SOUND_VOLUME, "VOLUME", text);
	value_line(picture, top, SOUND_OUTPUT, SOUND_OUTPUT, "OUTPUT", console_settings.stereo ? "STEREO" : "MONO");
	line_text(picture, top, SOUND_TEST, SOUND_TEST, "SOUND TEST");
	line_text(picture, top, SOUND_BACK + 1, SOUND_BACK, "BACK");
}

static void sound_test_overlay(console_picture *picture)
{
	const int top = 80;
	char text[16];

	draw_text_centred(picture, 48, 2, INK_HEADING, "SOUND TEST");
	snprintf(text, sizeof(text), "%02X%s", (unsigned)(SONG_FIRST + test_song),
		SONG_FIRST + test_song == SONG_ATTRACT ? " ATTRACT" : "");
	value_line(picture, top, TEST_MUSIC, TEST_MUSIC, "MUSIC", text);
	snprintf(text, sizeof(text), "%02X", (unsigned)(1 + test_effect));
	value_line(picture, top, TEST_EFFECT, TEST_EFFECT, "EFFECT", text);
	line_text(picture, top, TEST_STOP, TEST_STOP, "STOP");
	line_text(picture, top, TEST_BACK + 1, TEST_BACK, "BACK");
}

static void konami_page_overlay(console_picture *picture)
{
	static const char *const riders[RIDERS + 1] = { "OFF", "STEVE", "BILLY", "BOB", "CORMANO" };

	draw_text_centred(picture, 30, 2, INK_HEADING, "KONAMI CODE");
	value_line(picture, 66, 0, KONAMI_STAGE, "STAGE", konami_stage_label(console.konami_stage));
	draw_text_centred(picture, 66 + LINE_HEIGHT, 1, INK_BLUE, konami_stage_name(console.konami_stage));
	value_line(picture, 100, 0, KONAMI_LIVES, "LIVES", console.infinite_lives ? "INFINITE" : "NORMAL");
	value_line(picture, 100, 1, KONAMI_INVINCIBLE, "INVINCIBLE", on_off(console.invincible));
	value_line(picture, 100, 2, KONAMI_ONE_SHOT, "1 SHOT KILL", on_off(console.one_shot));
	value_line(picture, 100, 3, KONAMI_RIDER, "SAME RIDER", riders[console.same_rider]);
	line_text(picture, 164, 0, KONAMI_START, "START");
	line_text(picture, 164, 1, KONAMI_BACK, "BACK");
}

static void menu_signature(console_picture *picture)
{
	draw_small_letters_centred(picture, SIGNATURE_Y, SIGNATURE_COLOUR, "@cheviman  V" SSRIDERS_VERSION);
}

void menu_overlay(console_picture *picture)
{
	switch (console.page)
	{
	case PAGE_MENU:
		/* (no shade: the lines fall on the black under the title's arch, and a band would cut its letters) */
		for (int line = 0; line < menu_lines(); line++)
			centred_line(picture, MENU_Y, line, menu_items[menu_item(line)], menu_item(line) == MENU_MULTIPLAYER);
		menu_signature(picture);
		break;
	case PAGE_BOUNTY:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 64);
		draw_text_centred(picture, 56, 2, INK_HEADING, "BOUNTY HUNT");
		for (int item = 0; item < BOUNTY_ITEMS; item++)
			centred_line(picture, 88, item, bounty_items[item], item != BOUNTY_BACK);
		break;
	case PAGE_KONAMI:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 48);
		konami_page_overlay(picture);
		break;
	case PAGE_SOUND_TEST:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 48);
		sound_test_overlay(picture);
		break;
	case PAGE_OPTIONS:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 64);
		options_overlay(picture);
		break;
	case PAGE_CONTROLS:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 48);
		controls_overlay(picture);
		break;
	case PAGE_VIDEO:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 48);
		video_overlay(picture);
		break;
	default:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 48);
		sound_overlay(picture);
		break;
	}
}

void menu_pause_overlay(console_picture *picture, int choice)
{
	dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 96);
	draw_text_centred(picture, 64, 2, INK_HEADING, "PAUSE");
	for (int item = 0; item < CONSOLE_PAUSE_ITEMS; item++)
		draw_text_centred(picture, 100 + item * LINE_HEIGHT, 1, item == choice ? INK_GOLD : INK_WHITE,
			pause_items[item]);
}
