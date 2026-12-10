/**
 *    Name:        console.c
 *    Description: the console version's heart: the ports' controls onto the board (no coins: START brings a player
 *                 in), the continues, the pause, the settings onto the game, and the functions console/replaced.txt
 *                 puts in place of the game's
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The board runs on free play with its coin switches open. A player's button reaches the game only when he is in
 *    it (or on the screens that take a button to go on); START of one who is not puts his shoot button on the board
 *    for a moment, which on free play brings him in. The attract mode is the console's front end (presentation.c,
 *    menu.c) through dispatch_attract_step; a game's QUIT and RESTART happen inside its own frame, through
 *    dispatch_game_mode_scene.
 */
#include "console_internal.h"

#include <stdio.h>
#include <string.h>

console_state_t console = { .controls_waiting = -1, .stereo_sent = -1 };

#define JOIN_FRAMES     4      /* a START's button on the board: released a frame, then held three */
#define STARTING_MOST   120    /* frames a start may take before the menu comes back */
#define SETTLE_FRAMES   10     /* after CONTROLS takes a key: its press is no menu action */
#define ALL_PLAYERS     0x0Fu
#define PLAYER_BIT(p)   ((uint8_t)(1u << (p)))
#define SOUND_STEREO    0xFBu
#define SOUND_MONO      0xFAu

bool console_attach(const char *folder)
{
	bool letters, splash;

	console_open_page(PAGE_PRESENTATION);
	presentation_start();
	wide_power_on();
	letters = draw_load_font(folder);
	splash = draw_load_splash(folder);
	return letters && splash;
}

void console_open_page(int page)
{
	console.page = page;
	console.line = 0;
	console.frame = 0u;
	console.idle = 0u;
	console.actions = 0u;
	console.controls_waiting = -1;
}

/* ---- the attract mode's steps ---- */

void console_attract_step(unsigned step)
{
	mode_step = (uint16_t)((mode_step & 0xFF00u) | step);
	mode_timer = 0u;
	game_scene = 0u;
	scene_timer = 0u;
	scene_step = 0u;
	step_timer = 0u;
	scene_substep = 0u;
	substep_timer = 0u;
	scene_subsubstep = 0u;
	subsubstep_timer = 0u;
	scene_minor_step = 0u;
	minor_step_timer = 0u;
	scene_last_step = 0u;
}

/* As the game leaves its bonus stage for the attract mode (stop_bonus_stage), to the title's step */
void console_show_title(void)
{
	clear_all_display_ram();
	game_on = 0u;
	reset_players_and_stage_state();
	gameplay_started = 0u;
	players_playing = 0u;
	players_in_game = 0u;
	players_entering = 0u;
	players_continuing = 0u;
	players_dying = 0u;
	game_mode = GAME_MODE_ATTRACT;
	console_attract_step(ATTRACT_TITLE);
}

bool console_title_still(void)
{
	return (uint8_t)mode_step == ATTRACT_TITLE && game_scene >= TITLE_STILL_SCENE;
}

/* ---- the settings onto the game ---- */

void console_apply_settings(void)
{
	const uint8_t flip = console_settings.flipped_screen ? 1u : 0u;

	if (!console.settings_taken)
	{
		if (console_settings.difficulty == CONSOLE_GAMES_OWN)
			console_settings.difficulty = difficulty_in_use & 7;
		if (console_settings.lives == CONSOLE_GAMES_OWN)
			console_settings.lives = lives_per_credit >= 1u && lives_per_credit <= 9u ? lives_per_credit : 3;
		console.settings_taken = true;
	}
	free_play = 1u;
	difficulty_in_use = (uint8_t)console_settings.difficulty;
	lives_per_credit = (uint8_t)console_settings.lives;
	demo_sounds = console_settings.demo_sound ? 1u : 0u;
	power_on_sound_setting = console_settings.stereo ? 1u : 0u;
	if (console.stereo_sent != (int)console_settings.stereo)
	{
		enqueue_sound_byte(console_settings.stereo ? SOUND_STEREO : SOUND_MONO);
		console.stereo_sent = console_settings.stereo;
	}
	if (flip_screen != flip)
	{
		flip_screen = flip;
		apply_screen_flip();
	}
}

/* ---- the game ---- */

static uint8_t players_in(void)
{
	return (uint8_t)((players_playing | players_in_game | players_entering) & ALL_PLAYERS);
}

/* Whether a player who is not in the game may come into it: a new one always, one who lost his last life while he has
   continues left */
static bool can_return(int player)
{
	return console_settings.continues >= CONSOLE_CONTINUES_UNLIMITED || !(console.players & PLAYER_BIT(player))
		|| console.continues_used[player] < console_settings.continues;
}

static bool pausable_scene(void)
{
	return game_scene == SCENE_STAGE || game_scene == SCENE_BONUS;
}

void console_start_game(uint8_t starters)
{
	console_open_page(PAGE_STARTING);
	console.starters = starters;
	for (int player = 0; player < CONSOLE_PLAYERS; player++)
		console.join[player] = starters & PLAYER_BIT(player) ? JOIN_FRAMES : 0;
}

static void game_begins(void)
{
	const uint8_t starters = console.starters;

	console_open_page(PAGE_GAME);
	console.players = starters;
	console.playing = starters;
	memset(console.continues_used, 0, sizeof(console.continues_used));
}

static void count_continues(void)
{
	const uint8_t now = players_in();
	const uint8_t returned = (uint8_t)(now & ~console.playing & console.players);

	for (int player = 0; player < CONSOLE_PLAYERS; player++)
		if ((returned & PLAYER_BIT(player)) && console.continues_used[player] < UINT8_MAX)
			console.continues_used[player]++;
	console.players |= now;
	console.playing = now;
	/* a player with none left gets no CONTINUE countdown */
	for (int player = 0; player < CONSOLE_PLAYERS; player++)
		if ((players_continuing & PLAYER_BIT(player)) && !can_return(player))
			players_continuing &= (uint8_t)~PLAYER_BIT(player);
}

/* The button a START (or a start from the menu) puts on the board, over what the player holds */
static uint8_t with_join(int player, uint8_t held)
{
	if (console.join[player] == 0)
		return held;
	console.join[player]--;
	if (console.join[player] == JOIN_FRAMES - 1)
		return (uint8_t)(held & ~SSRIDERS_BUTTON1);
	return (uint8_t)(held | SSRIDERS_BUTTON1);
}

static void game_controls(const uint8_t pressed[CONSOLE_PLAYERS], uint8_t starts)
{
	/* the end screen's button to go on, and the initials: every player's buttons */
	const bool any_button = game_scene == SCENE_END_SCREEN && scene_step >= 3u;
	uint8_t playing;

	count_continues();
	playing = players_in();
	for (int player = 0; player < CONSOLE_PLAYERS; player++)
	{
		uint8_t held = pressed[player];

		if (starts & PLAYER_BIT(player))
		{
			/* of one not in it: in; of one in it, in a scene (no pause there): its button, which skips what the
			   game lets a button skip */
			if (playing & PLAYER_BIT(player) ? !pausable_scene() : can_return(player))
				console.join[player] = JOIN_FRAMES;
		}
		if (!(playing & PLAYER_BIT(player)) && !any_button)
			held &= (uint8_t)~(SSRIDERS_BUTTON1 | SSRIDERS_BUTTON2);
		ssriders_board.players[player] = (uint8_t)~with_join(player, held);
	}
}

/* ---- the controls ---- */

/* What a player newly presses out of a game, as the menus take it */
static void menu_actions(int player, uint8_t fresh, bool start)
{
	uint32_t actions = 0u;

	if (fresh & SSRIDERS_UP)
		actions |= ACTION_BIT(ACTION_UP);
	if (fresh & SSRIDERS_DOWN)
		actions |= ACTION_BIT(ACTION_DOWN);
	if (fresh & SSRIDERS_LEFT)
		actions |= ACTION_BIT(ACTION_LEFT);
	if (fresh & SSRIDERS_RIGHT)
		actions |= ACTION_BIT(ACTION_RIGHT);
	if (fresh & SSRIDERS_BUTTON1)
		actions |= ACTION_BIT(ACTION_ACCEPT);
	if (fresh & SSRIDERS_BUTTON2)
		actions |= ACTION_BIT(ACTION_BACK);
	if (start)
		actions |= ACTION_BIT(ACTION_START);
	if (actions)
		console.chooser = player;
	console.actions |= actions;
}

void console_actions(uint32_t pressed)
{
	if (console.page != PAGE_GAME && console.page != PAGE_STARTING)
		console.actions |= pressed;
}

void console_controls(const uint8_t pressed[CONSOLE_PLAYERS], uint8_t starts)
{
	uint8_t fresh[CONSOLE_PLAYERS];

	if (console.arcade_test)
		return;
	for (int player = 0; player < CONSOLE_PLAYERS; player++)
	{
		fresh[player] = (uint8_t)(pressed[player] & ~console.held[player]);
		console.held[player] = pressed[player];
	}
	ssriders_board.coins = 0xFF;    /* (active low: every coin and service switch open) */
	if (console.page == PAGE_STARTING && game_mode == GAME_MODE_PLAY)
		game_begins();
	if (console.page == PAGE_GAME)
	{
		game_controls(pressed, starts);
		return;
	}
	for (int player = 0; player < CONSOLE_PLAYERS; player++)
	{
		if (console.page == PAGE_STARTING)
			ssriders_board.players[player] = (uint8_t)~with_join(player, 0u);
		else
		{
			ssriders_board.players[player] = 0xFF;
			menu_actions(player, fresh[player], (starts & PLAYER_BIT(player)) != 0);
		}
	}
}

void console_controls_held(const uint8_t pressed[CONSOLE_PLAYERS])
{
	memcpy(console.held, pressed, sizeof(console.held));
}

/* ---- the pause ---- */

bool console_can_pause(void)
{
	return console.page == PAGE_GAME && !console.quitting && game_mode == GAME_MODE_PLAY && pausable_scene();
}

bool console_start_pauses(int player)
{
	return player >= 0 && player < CONSOLE_PLAYERS && console_can_pause() && (players_in() & PLAYER_BIT(player)) != 0u;
}

void console_pause_overlay(console_picture *picture, int choice)
{
	menu_pause_overlay(picture, choice);
}

void console_quit_game(void)
{
	console.quitting = true;
}

void console_restart_game(void)
{
	console.quitting = true;
	console.restarting = true;
}

/* ---- the game's functions the console puts its own in place of (console/replaced.txt) ---- */

/* The attract mode: the console's presentation, its menu over the title, the game's own attract left alone */
void dispatch_attract_step(uint32_t input_byte, uint32_t input_word, uint32_t input_word_high, uint32_t input_word_mid,
	uint32_t input_word_low)
{
	bool run = true;

	if (console.arcade_test)
	{
		original_dispatch_attract_step(input_byte, input_word, input_word_high, input_word_mid, input_word_low);
		return;
	}
	console_apply_settings();
	if (console.page == PAGE_GAME)
		console_open_page(PAGE_ATTRACT);    /* the game is over: its own attract goes on, any button the menu */
	console.frame++;
	switch (console.page)
	{
	case PAGE_PRESENTATION:
		switch (presentation_frame(console.actions))
		{
		case PRESENTATION_HOLD:
			run = false;
			break;
		case PRESENTATION_OVER:    /* (left alone: the attract mode goes on, any button the menu) */
			console_open_page(PAGE_ATTRACT);
			console_attract_step(ATTRACT_AFTER_LOGO);
			break;
		case PRESENTATION_SKIPPED:
			console_open_page(PAGE_MENU);
			console_show_title();
			run = false;
			break;
		default:
			break;
		}
		break;
	case PAGE_STARTING:
		if (console.frame > STARTING_MOST)
			console_open_page(PAGE_MENU);
		break;
	case PAGE_ATTRACT:
		if (console.actions)
		{
			console_open_page(PAGE_MENU);
			console_show_title();
			run = false;
		}
		break;
	default:
		menu_frame(console.actions);
		run = console.page == PAGE_STARTING || console.page == PAGE_ATTRACT || !console_title_still();
		break;
	}
	console.actions = 0u;
	if (run)
		original_dispatch_attract_step(input_byte, input_word, input_word_high, input_word_mid, input_word_low);
}

/* A game's frame: QUIT and RESTART end it here, inside it as its own scenes do */
void dispatch_game_mode_scene(uint32_t input_byte, uint32_t input_word, uint32_t input_word_high, uint32_t input_word_mid,
	uint32_t input_word_low)
{
	if (console.quitting)
	{
		const bool again = console.restarting;

		console.quitting = false;
		console.restarting = false;
		queue_or_play_sound(0u, 0u);    /* (the stage's music stopped, as a game's start does) */
		console_show_title();
		if (again)
			console_start_game(console.players);
		else
			console_open_page(PAGE_MENU);
		return;
	}
	original_dispatch_game_mode_scene(input_byte, input_word, input_word_high, input_word_mid, input_word_low);
}

/* The box of a player who may come in: PRESS and START in turn where JOIN NOW stands, nothing for one with no
   continues left */
void draw_join_now_text(uint8_t string_index)
{
	const int player = string_index & 3;
	const char *word;
	uint32_t position;
	uint32_t cursor, offset;

	original_draw_join_now_text(string_index);
	if (console.arcade_test)
		return;
	/* ('@' is the font's blank; eight cells, JOIN NOW's) */
	if (console.page == PAGE_GAME && !can_return(player))
		word = "@@@@@@@@";
	else
		word = (vblank_count & 0x20u) != 0u ? "@PRESS@@" : "@START@@";
	cursor = tile_ram_cursor;
	offset = fetch_x_offset_0_7;
	position = data_0049e8[player];
	tile_ram_cursor = position;
	probe_tile_kind_0_15 = 0xA0u;    /* (the text's priority bits, as draw_mixed_digit_string sets them) */
	for (int at = 0; word[at]; at++)
		position = draw_font_glyph(0u, (uint8_t)(word[at] - '0'), position, font_table_0090e4[0]);
	tile_ram_cursor = cursor;
	fetch_x_offset_0_7 = offset;
}

/* ---- the picture over the board's ---- */

void console_overlay(console_picture *picture)
{
	if (console.arcade_test)
		return;
	switch (console.page)
	{
	case PAGE_PRESENTATION:
		presentation_overlay(picture);
		break;
	case PAGE_ATTRACT:
	case PAGE_STARTING:
		break;
	case PAGE_GAME:
		if (console_wide_hidden_left())
			draw_fill(picture, -picture->left, 0, console_wide_hidden_left(), SSRIDERS_VIDEO_HEIGHT, 0x000000u);
		if (console_wide_hidden_right())
			draw_fill(picture, SSRIDERS_VIDEO_WIDTH + picture->right - console_wide_hidden_right(), 0,
				console_wide_hidden_right(), SSRIDERS_VIDEO_HEIGHT, 0x000000u);
		break;
	default:
		menu_overlay(picture);
		break;
	}
}

/* ---- the rest of the ports' API ---- */

bool console_quit_requested(void)
{
	return console.quit;
}

bool console_fast_forward(void)
{
	return false;
}

bool console_lan_reset_wanted(void)
{
	return false;
}

void console_lan_begin(void)
{
}

bool console_lan_playing(void)
{
	return false;
}

bool console_lan_frame(uint8_t pressed, bool start)
{
	(void)pressed;
	(void)start;
	return false;
}

void console_lan_quit(void)
{
}

uint32_t console_lan_frame_number(void)
{
	return 0u;
}

bool console_coins_on(void)
{
	return false;
}

void console_coin(int player)
{
	(void)player;
}

int console_controls_player(void)
{
	return console.controls_player;
}

int console_controls_waiting(void)
{
	return console.page == PAGE_CONTROLS ? console.controls_waiting : -1;
}

void console_controls_bound(void)
{
	console.controls_waiting = -1;
	console.controls_settle = SETTLE_FRAMES;
}

bool console_controls_defaults(void)
{
	const bool wanted = console.controls_defaults;

	console.controls_defaults = false;
	return wanted;
}

void console_arcade_test(void)
{
	console.arcade_test = true;
}

void console_describe(char *text, size_t size)
{
	static const char *const pages[PAGE_COUNT] = { "presentation", "attract", "menu", "bounty hunt", "options",
		"controls", "video", "sound", "starting", "game" };

	snprintf(text, size, "page %s, line %d, mode %u step %u scene %u, players %X playing %X, lives %u %u %u %u, "
		"difficulty %u, continues used %u %u %u %u%s", pages[console.page], console.line, (unsigned)game_mode,
		(unsigned)(uint8_t)mode_step, (unsigned)game_scene, (unsigned)console.players, (unsigned)players_in(),
		(unsigned)PLAYER_RECORD(PLAYER_RECORD_ADDRESS(0))->lives,
		(unsigned)PLAYER_RECORD(PLAYER_RECORD_ADDRESS(1))->lives,
		(unsigned)PLAYER_RECORD(PLAYER_RECORD_ADDRESS(2))->lives,
		(unsigned)PLAYER_RECORD(PLAYER_RECORD_ADDRESS(3))->lives, (unsigned)difficulty_in_use,
		console.continues_used[0], console.continues_used[1], console.continues_used[2], console.continues_used[3],
		console.quit ? ", quit" : "");
}
