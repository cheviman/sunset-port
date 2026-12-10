/**
 *    Name:        menu.c
 *    Description: the console version's menus over the attract mode's title (ARCADE, BOUNTY HUNT, MULTIPLAYER,
 *                 OPTIONS, EXIT; OPTIONS' CONTROLS, VIDEO and SOUND) and the pause's
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    BOUNTY HUNT's modes and MULTIPLAYER are entries that do nothing yet (console/PLAN.md 1, 11, 13, 14, 16).
 */
#include "console_internal.h"

#include <stdio.h>

#define COLOUR_ITEM      0xFFFFFFu
#define COLOUR_CHOSEN    0xFFD000u
#define COLOUR_HEADING   0xFF5028u
#define COLOUR_OFF       0x808080u    /* an entry that does nothing yet */

#define IDLE_MOST        1775u    /* frames on the menu, half a minute, before the attract mode plays */
#define WAITING_MOST     300u     /* frames CONTROLS waits for a key */

#define MENU_Y           98       /* under the title's SUNSET RIDERS, over its KONAMI */
#define LINE_HEIGHT      16
#define CONTROLS_LABEL_X 70
#define CONTROLS_KEY_X   150

#define PRESSED(actions, action)   (((actions) & ACTION_BIT(action)) != 0u)

/* The pages' lines (their order is the screen's) */
enum { MENU_ARCADE, MENU_BOUNTY, MENU_MULTIPLAYER, MENU_OPTIONS, MENU_EXIT, MENU_ITEMS };
/* BOUNTY HUNT's modes, each in its place for when it is made */
enum { BOUNTY_FREE_PLAY, BOUNTY_BOSS_RUSH, BOUNTY_BONUS_STAGES, BOUNTY_LONE_RIDER, BOUNTY_BACK, BOUNTY_ITEMS };
enum { OPTIONS_CONTROLS, OPTIONS_DIFFICULTY, OPTIONS_LIVES, OPTIONS_CONTINUES, OPTIONS_VIDEO, OPTIONS_SOUND,
	OPTIONS_BACK, OPTIONS_ITEMS };
/* CONTROLS: the player, a line a control, DEFAULTS and BACK */
enum { CONTROLS_PLAYER_LINE, CONTROLS_FIRST, CONTROLS_DEFAULTS = CONTROLS_FIRST + CONTROLS, CONTROLS_BACK,
	CONTROLS_ITEMS };
enum { VIDEO_WINDOW, VIDEO_FULL_SCREEN, VIDEO_PIXELS, VIDEO_INTEGER_SCALE, VIDEO_WIDE, VIDEO_VSYNC, VIDEO_FPS,
	VIDEO_SCREEN, VIDEO_BACK, VIDEO_ITEMS };
enum { SOUND_DEMO, SOUND_VOLUME, SOUND_OUTPUT, SOUND_BACK, SOUND_ITEMS };

static const char *const menu_items[MENU_ITEMS] = { "ARCADE", "BOUNTY HUNT", "MULTIPLAYER", "OPTIONS", "EXIT" };
static const char *const bounty_items[BOUNTY_ITEMS] = { "FREE PLAY", "BOSS RUSH", "BONUS STAGES", "LONE RIDER",
	"BACK" };
static const char *const control_names[CONTROLS] = { "UP", "DOWN", "LEFT", "RIGHT", "SHOOT", "JUMP", "START" };
static const char *const pause_items[CONSOLE_PAUSE_ITEMS] = { "CONTINUE", "RESTART", "QUIT GAME" };

static int page_items(int page)
{
	switch (page)
	{
	case PAGE_MENU:
		return MENU_ITEMS;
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
	switch (console.line)
	{
	case MENU_ARCADE:
		console_start_game((uint8_t)(1u << console.chooser));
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
	else if (!picked)
		return;
	else if (console.line == CONTROLS_DEFAULTS)
		console.controls_defaults = true;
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
		settings->wide = step(settings->wide, move, 0, WIDE_KINDS - 1);
		break;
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

void menu_frame(uint32_t actions)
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
	if (PRESSED(actions, ACTION_BACK))
	{
		if (console.page == PAGE_BOUNTY)
			back_to(PAGE_MENU, MENU_BOUNTY);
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
	*y = 36 + (CONTROLS_FIRST + control) * LINE_HEIGHT;
	return true;
}

static void dim(console_picture *picture, int y, int height, int keep)
{
	draw_shade(picture, -picture->left, y, picture->left + SSRIDERS_VIDEO_WIDTH + picture->right, height, keep);
}

static void line_text(console_picture *picture, int top, int line, const char *text, bool off)
{
	const uint32_t colour = line == console.line ? COLOUR_CHOSEN : off ? COLOUR_OFF : COLOUR_ITEM;

	draw_text_centred(picture, top + line * LINE_HEIGHT, 1, colour, text);
}

static void value_line(console_picture *picture, int top, int line, const char *name, const char *value)
{
	char text[64];

	snprintf(text, sizeof(text), "%s: %s", name, value);
	line_text(picture, top, line, text, false);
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

	draw_text_centred(picture, 40, 2, COLOUR_HEADING, "OPTIONS");
	line_text(picture, top, OPTIONS_CONTROLS, "CONTROLS", false);
	value_line(picture, top, OPTIONS_DIFFICULTY, "DIFFICULTY", difficulties[console_settings.difficulty & 7]);
	snprintf(text, sizeof(text), "%d", console_settings.lives);
	value_line(picture, top, OPTIONS_LIVES, "LIVES", text);
	snprintf(text, sizeof(text), "%d", console_settings.continues);
	value_line(picture, top, OPTIONS_CONTINUES, "CONTINUES",
		console_settings.continues >= CONSOLE_CONTINUES_UNLIMITED ? "UNLIMITED" : text);
	line_text(picture, top, OPTIONS_VIDEO, "VIDEO", false);
	line_text(picture, top, OPTIONS_SOUND, "SOUND", false);
	line_text(picture, top, OPTIONS_BACK, "BACK", false);
}

static void controls_overlay(console_picture *picture)
{
	const int top = 36;
	char text[32];

	draw_text_centred(picture, 14, 2, COLOUR_HEADING, "CONTROLS");
	snprintf(text, sizeof(text), "< PLAYER %d >", console.controls_player + 1);
	line_text(picture, top, CONTROLS_PLAYER_LINE, text, false);
	for (int control = 0; control < CONTROLS; control++)
	{
		const int line = CONTROLS_FIRST + control;
		const int y = top + line * LINE_HEIGHT;

		draw_text(picture, CONTROLS_LABEL_X, y, 1, line == console.line ? COLOUR_CHOSEN : COLOUR_ITEM,
			control_names[control]);
		if (console.controls_waiting == control)
			draw_text(picture, CONTROLS_KEY_X, y, 1, COLOUR_CHOSEN, "PRESS...");
	}
	line_text(picture, top, CONTROLS_DEFAULTS, "DEFAULTS", false);
	line_text(picture, top, CONTROLS_BACK, "BACK", false);
}

static void video_overlay(console_picture *picture)
{
	static const char *const pixels[PIXELS_KINDS] = { "SHARP", "SMOOTH", "BILINEAR", "CRT" };
	static const char *const wide[WIDE_KINDS] = { "OFF", "16:9", "20:9", "16:10" };
	const console_settings_t *settings = &console_settings;
	const int top = 52;
	char text[16];

	draw_text_centred(picture, 24, 2, COLOUR_HEADING, "VIDEO");
	snprintf(text, sizeof(text), "X%d", settings->window_scale);
	value_line(picture, top, VIDEO_WINDOW, "WINDOW", text);
	value_line(picture, top, VIDEO_FULL_SCREEN, "FULL SCREEN", on_off(settings->full_screen));
	value_line(picture, top, VIDEO_PIXELS, "PIXELS", pixels[settings->pixels]);
	value_line(picture, top, VIDEO_INTEGER_SCALE, "INTEGER SCALE", on_off(settings->integer_scale));
	value_line(picture, top, VIDEO_WIDE, "WIDE", wide[settings->wide]);
	value_line(picture, top, VIDEO_VSYNC, "VSYNC", on_off(settings->vsync));
	value_line(picture, top, VIDEO_FPS, "FPS", on_off(settings->fps));
	value_line(picture, top, VIDEO_SCREEN, "SCREEN", settings->flipped_screen ? "UPSIDE DOWN" : "NORMAL");
	line_text(picture, top, VIDEO_BACK, "BACK", false);
}

static void sound_overlay(console_picture *picture)
{
	const int top = 80;
	char text[16];

	draw_text_centred(picture, 48, 2, COLOUR_HEADING, "SOUND");
	value_line(picture, top, SOUND_DEMO, "DEMO SOUND", on_off(console_settings.demo_sound));
	snprintf(text, sizeof(text), "%d", console_settings.volume);
	value_line(picture, top, SOUND_VOLUME, "VOLUME", text);
	value_line(picture, top, SOUND_OUTPUT, "OUTPUT", console_settings.stereo ? "STEREO" : "MONO");
	line_text(picture, top, SOUND_BACK, "BACK", false);
}

void menu_overlay(console_picture *picture)
{
	switch (console.page)
	{
	case PAGE_MENU:
		dim(picture, MENU_Y - 6, MENU_ITEMS * LINE_HEIGHT + 8, 96);
		for (int item = 0; item < MENU_ITEMS; item++)
			line_text(picture, MENU_Y, item, menu_items[item], item == MENU_MULTIPLAYER);
		draw_text(picture, 4, SSRIDERS_VIDEO_HEIGHT - 12, 1, COLOUR_OFF, SSRIDERS_VERSION);
		break;
	case PAGE_BOUNTY:
		dim(picture, 0, SSRIDERS_VIDEO_HEIGHT, 64);
		draw_text_centred(picture, 56, 2, COLOUR_HEADING, "BOUNTY HUNT");
		for (int item = 0; item < BOUNTY_ITEMS; item++)
			line_text(picture, 88, item, bounty_items[item], item != BOUNTY_BACK);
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
	draw_text_centred(picture, 64, 2, COLOUR_HEADING, "PAUSE");
	for (int item = 0; item < CONSOLE_PAUSE_ITEMS; item++)
		draw_text_centred(picture, 100 + item * LINE_HEIGHT, 1, item == choice ? COLOUR_CHOSEN : COLOUR_ITEM,
			pause_items[item]);
}
