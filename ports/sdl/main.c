/**
 *    Name:        main.c
 *    Description: the game in a window: SDL shows its screen, plays its sound, reads the controls and keeps the
 *                 pace, around the same game and board the headless runs check
 *    Version:     0.2.0
 *    Created:     08-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Usage: ssriders [--script FILE [--fast]] [--hashes FILE] [--video-hashes FILE] [--sound-hashes FILE]
 *                    [--service] [--assets FOLDER or PACK] [--game ROMSET] [--write-pack FILE]
 *
 *    Sunset Riders Arcade, the arcade game as it is (runtime/src/game.c and the program): this file only wraps it,
 *    as tmnt-port's window does. When each frame is done the port reads the keyboard and the game controllers into
 *    the board's inputs for the next one, closes the frame's sound and queues it, puts the frame in the window, and
 *    waits for the frame's time (the board's 59.185 a second) to pass. The console version (SSRIDERS_CONSOLE,
 *    console/) is not built yet: where it comes in is marked.
 *
 *    The game's data is its assets (game/assets.h): --assets (a folder, or a pack: ssriders.assets), or the pack
 *    beside the executable (beside the .app on macOS) or in the folder of what the game keeps (beside the executable
 *    on Windows, the user's own folder for it elsewhere: saves_folder), or the folder 'assets' beside the
 *    executable, up to three folders above it, or in the current folder. Where there is none, the first run makes
 *    the pack from the player's ROM set (first_run.c): the one --game names, else ssriders.zip, ssriders.7z or rom/
 *    beside the game or in that folder, or a set dropped on its window. A pack of another version of the game is
 *    made again. --write-pack writes the pack of the assets loaded (for the devices) and stops. The game starts with
 *    the factory settings every time (the EEPROM's, from the assets).
 *
 *    --script plays a control script (ssriders/script.h) instead of the keyboard, to its end; --fast runs it without
 *    waiting for the frames' time. --hashes, --video-hashes and --sound-hashes write for each frame the hashes kref
 *    writes, so a run in the window compares with the reference frame by frame. --service holds the test switch all
 *    along (from the start: the board then resets its EEPROM).
 *
 *    Controls (the cabinet has four players, each with a joystick, a shoot and a jump button, a coin slot and a
 *    service button, and no start buttons), the defaults of controls.ini (controls.c, in the folder of what the
 *    game keeps):
 *      arrows                         move (player 1; 2: R F D G, 3: I J K L, 4: the keypad)
 *      Z or left Ctrl                 shoot          X or left Alt     jump
 *      5, 6, 7, 8                     coins 1-4      9                 service 1
 *      F2                             the test switch (held: the test mode's menu)
 *      Escape                         quit           F11 or Alt+Enter  full screen
 *      F3                             smooth or sharp pixels
 *      F4                             integer scale: every pixel of the game's the same size
 *    Game controllers, players 1 to 4 in the order they are plugged: the pad or the left stick moves, A shoots,
 *    B jumps, Back is the coin.
 */
#include "assets_pack.h"
#include "controls.h"
#include "first_run.h"

#include "game/data.h"
#include "game/game.h"
#include "ssriders/machine.h"
#include "ssriders/program.h"
#include "ssriders/script.h"
#include "ssriders/sound_board.h"
#include "ssriders/video.h"

#ifdef SSRIDERS_CONSOLE
#include "console.h"
#endif
#ifdef SSRIDERS_TOUCH
#include "touch.h"         /* (a touch screen: player 1's controls) */
#endif

#include "port_sdl.h"           /* SDL 3; or its names over a device's own SDL 2 (sdl2_layer.h) */
#ifndef SSRIDERS_SDL2_LAYER
#include <SDL3/SDL_main.h> /* (the program's start as each platform has it: WinMain, Android's activity) */
#endif

#ifdef __SWITCH__
#include <switch.h>        /* romfsInit: the game's own files, its .nsp's or .nro's */
#include <sys/stat.h>
#endif
#if !defined(_WIN32) && !defined(SSRIDERS_HANDHELD)
#include <unistd.h>        /* (isatty: a computer's log, open_log) */
#endif

#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SSRIDERS_CONSOLE
#define TITLE               "Sunset Riders"
#define FILE_NAME           "ssriders"
#else
#define TITLE               "Sunset Riders Arcade"
#define FILE_NAME           "ssriders-arcade"
#endif
#ifdef __SWITCH__
#define SWITCH_FOLDER       "sdmc:/switch/" FILE_NAME    /* the game's folder on the SD card: its settings, its log */
#endif
#define PREF_NAME           "Sunset Riders"             /* (SDL_GetPrefPath's folder) */
#define CONTROLS_FILE       "controls.ini"              /* (each player's keys and buttons: controls.c) */
#define MAPPINGS_FILE       "gamecontrollerdb.txt"      /* more game controllers for SDL (SDL_GameControllerDB's) */
#define LOG_RUNS            3                           /* the runs whose logs are kept: .log, .1.log, .2.log */
#define PLAYERS             CONTROL_PLAYERS
#define WINDOW_SCALE        3
#define STICK_DEAD_ZONE     8000
#define QUEUE_FRAMES_MAX    6          /* sound queued beyond this many frames is dropped */
/* the board's refresh: 6 MHz pixels, 384 a line, 264 lines */
#define FRAME_RATE_NUMERATOR    6000000u
#define FRAME_RATE_DENOMINATOR  (384u * 264u)

#define USAGE "Usage: ssriders [--script FILE [--fast]] [--hashes FILE] [--video-hashes FILE] [--sound-hashes FILE]" \
	" [--service] [--assets FOLDER or PACK] [--game ROMSET] [--write-pack FILE]"

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_AudioStream *audio;     /* the sound's stream, on the default device (open_audio) */
static SDL_Gamepad *controllers[PLAYERS];
#ifndef SSRIDERS_CONSOLE
static bool smooth;                  /* F3: the picture as SDL softens it */
static bool integer_scale;           /* F4: the picture a whole number of times its pixels */
#endif
static uint64_t next_frame;          /* performance counter value the next frame waits for */
static bool vsync_on;                /* the renderer shows each frame at the screen's refresh (apply_vsync) */
static ssriders_script *script;
static uint64_t script_frames;
static bool fast;
static bool service_held;            /* --service: the test switch on all along */
static FILE *hashes;
static FILE *video_hashes;
static FILE *sound_hashes;
static const char *rom_set_option;   /* --game */
static ssriders_frame frame_drawn;   /* the frame the video drew when VBLANK started */

/* ---- the pixels: sharp, smooth ("sharp bilinear": a whole number of times with sharp pixels into 'scaled',
   then that softened the rest of the way, so only the pixels' edges blend), plain bilinear, or CRT (a
   multiplying overlay on smooth pixels, the size the picture is shown at), as tmnt-port's ---- */

#define CRT_SCANLINE_DARK  0.45    /* how much the scanlines' edges darken (their middles keep it all) */
#define CRT_MASK           0.80    /* the other two channels in a phosphor column */
#define CRT_VIGNETTE       0.18    /* how much the corners darken */

static SDL_Texture *scaled;
static int scaled_times;
static SDL_Texture *crt_overlay;
static int crt_width, crt_height;

/* For each pixel of the shown picture: its game row's scanline (bright in the middle, dark at the edges),
   the column's phosphor (red, green, blue in turn), and the vignette toward the edges */
static void make_crt_overlay(int width, int height)
{
	uint32_t *pixels;
	int pitch = 0;

	if (crt_overlay && crt_width == width && crt_height == height)
		return;
	if (crt_overlay)
		SDL_DestroyTexture(crt_overlay);
	crt_overlay = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
	crt_width = width;
	crt_height = height;
	if (!crt_overlay || !SDL_LockTexture(crt_overlay, NULL, (void **)&pixels, &pitch))
		return;
	for (int y = 0; y < height; y++)
	{
		const double row = (y + 0.5) * SSRIDERS_VIDEO_HEIGHT / height;
		const double scan = 1.0 - CRT_SCANLINE_DARK * (1.0 - sin(3.14159265358979 * (row - floor(row))));
		const double dy = (2.0 * y / height - 1.0);

		for (int x = 0; x < width; x++)
		{
			const double dx = (2.0 * x / width - 1.0);
			const double light = scan * (1.0 - CRT_VIGNETTE * (dx * dx * dy * dy));
			const int phosphor = x % 3;
			const int red = (int)(255.0 * light * (phosphor == 0 ? 1.0 : CRT_MASK));
			const int green = (int)(255.0 * light * (phosphor == 1 ? 1.0 : CRT_MASK));
			const int blue = (int)(255.0 * light * (phosphor == 2 ? 1.0 : CRT_MASK));

			pixels[y * (pitch / 4) + x] = 0xFF000000u | (uint32_t)red << 16 | (uint32_t)green << 8 | (uint32_t)blue;
		}
	}
	SDL_UnlockTexture(crt_overlay);
	SDL_SetTextureBlendMode(crt_overlay, SDL_BLENDMODE_MOD);
}

/* The kind of pixels shown (0 sharp, 1 smooth, 2 bilinear, 3 CRT): the console's OPTIONS; the arcade's F3, sharp
   or plain bilinear (the picture as SDL scales it) */
static int pixels_kind(void)
{
#ifdef SSRIDERS_CONSOLE
	return console_settings.pixels;
#else
	return smooth ? 2 : 0;
#endif
}

static bool integer_scale_on(void)
{
#ifdef SSRIDERS_CONSOLE
	return console_settings.integer_scale;
#else
	return integer_scale;
#endif
}

/* ---- the picture ---- */

/* A frame a whole frame's time behind the game's pace (a screen a little slower than the board's 59.19 a second, or
   the machine busy) is not shown, so that it does not wait for the screen's refresh: the game, and its sound, keep
   their pace (as tmnt-port's; every frame is still drawn) */
static bool frame_behind(void)
{
	return vsync_on && SDL_GetPerformanceCounter()
		> next_frame + SDL_GetPerformanceFrequency() * FRAME_RATE_DENOMINATOR / FRAME_RATE_NUMERATOR;
}

#ifdef SDL_PLATFORM_IOS
/* ---- iOS and iPadOS ---- */

static bool ios_background;    /* the app gone to the background (ios_app_events): nothing drawn there */

/* The app's Documents folder, which the Files app shows as the app's own (Info.plist's UIFileSharingEnabled and
   LSSupportsOpeningDocumentsInPlace): the device's folder, where the player puts the ROM set, and the folder of what
   the game keeps and of its log. HOME is the app's own container on iOS. The caller frees it (SDL_free) */
static char *ios_documents(void)
{
	const char *home = getenv("HOME");
	const size_t length = (home ? strlen(home) : 0) + sizeof("/Documents/");
	char *folder = SDL_malloc(length);

	if (folder)
		snprintf(folder, length, "%s/Documents/", home ? home : "");
	return folder;
}

/* The app going to the background and coming back, as SDL sends them (an event watch: at once, before the frame's
   events are read, as iOS may give the app no more time): from SDL_EVENT_WILL_ENTER_BACKGROUND to
   SDL_EVENT_DID_ENTER_FOREGROUND nothing is drawn (present), an app's GPU work being refused there */
static bool ios_app_events(void *data, SDL_Event *event)
{
	(void)data;
	if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND)
		ios_background = true;
	else if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND)
		ios_background = false;
	return true;
}

/* The width of each of the screen's sides the notch or the Dynamic Island takes in landscape (the window's safe area,
   SDL's: the larger of its left and right), in the renderer's pixels for a screen 'out_width' of them wide: the
   picture stays between them (present). 0 where none is known */
static int ios_side_inset(int out_width)
{
	SDL_Rect safe;
	int points = 0, points_high = 0;

	if (!window || !SDL_GetWindowSize(window, &points, &points_high) || points <= 0
		|| !SDL_GetWindowSafeArea(window, &safe))
		return 0;
	return (int)(SDL_max(safe.x, points - (safe.x + safe.w)) * (double)out_width / points + 0.5);
}
#endif

/* The picture in the window, as large as it fits with its proportions (INTEGER SCALE: a whole number of times) */
static void present(void)
{
	const int kind = pixels_kind();
	int out_width = 0, out_height = 0;
	double scale;
	SDL_Rect frame;
	SDL_FRect to;    /* ('frame' as SDL draws with it) */

#ifdef SDL_PLATFORM_IOS
	if (ios_background)
		return;    /* (the app in the background: iOS refuses its GPU work there) */
#endif
	SDL_GetRenderOutputSize(renderer, &out_width, &out_height);
	/* (console: WIDE chosen again as a phone's screen changes, tmnt-port's follow_screen; its wider view here) */
	scale = SDL_min((double)out_width / SSRIDERS_VIDEO_WIDTH, (double)out_height / SSRIDERS_VIDEO_HEIGHT);
#ifdef SDL_PLATFORM_IOS
	{
		/* (the picture between those sides: as wide as fits there) */
		const int room = out_width - 2 * ios_side_inset(out_width);

		if (room > 0)
			scale = SDL_min(scale, (double)room / SSRIDERS_VIDEO_WIDTH);
	}
#endif
	if (integer_scale_on() && scale >= 1.0)
		scale = floor(scale);
	frame.w = (int)(SSRIDERS_VIDEO_WIDTH * scale);
	frame.h = (int)(SSRIDERS_VIDEO_HEIGHT * scale);
	frame.x = (out_width - frame.w) / 2;
	frame.y = (out_height - frame.h) / 2;
#ifdef SSRIDERS_TOUCH
	touch_layout(out_width, out_height, &frame);    /* (a tall screen: the picture at the top, the controls under it) */
#endif
	SDL_RectToFRect(&frame, &to);
	SDL_SetTextureScaleMode(texture, kind == 2 ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	if (kind == 1 || kind == 3)
	{
		const int times = SDL_max(1, (int)scale);
		const SDL_FRect whole = { 0.0f, 0.0f, (float)(SSRIDERS_VIDEO_WIDTH * times),
			(float)(SSRIDERS_VIDEO_HEIGHT * times) };

		if (!scaled || scaled_times != times)
		{
			if (scaled)
				SDL_DestroyTexture(scaled);
			scaled = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
				SSRIDERS_VIDEO_WIDTH * times, SSRIDERS_VIDEO_HEIGHT * times);
			if (scaled)
			{
				SDL_SetTextureScaleMode(scaled, SDL_SCALEMODE_LINEAR);
				/* (the picture as it is: SDL 3 blends a texture with an alpha channel unless told not to) */
				SDL_SetTextureBlendMode(scaled, SDL_BLENDMODE_NONE);
			}
			scaled_times = times;
		}
		if (scaled)
		{
			SDL_SetRenderTarget(renderer, scaled);
			SDL_RenderTexture(renderer, texture, NULL, &whole);
			SDL_SetRenderTarget(renderer, NULL);
			SDL_RenderClear(renderer);
			SDL_RenderTexture(renderer, scaled, &whole, &to);
		}
		else
			SDL_RenderTexture(renderer, texture, NULL, &to);
		if (kind == 3)
		{
			make_crt_overlay(frame.w, frame.h);
			if (crt_overlay)
				SDL_RenderTexture(renderer, crt_overlay, NULL, &to);
		}
	}
	else
		SDL_RenderTexture(renderer, texture, NULL, &to);
	/* (console: OPTIONS > FPS over the picture, tmnt-port's count_fps and draw_fps) */
#ifdef SSRIDERS_TOUCH
	touch_draw(renderer, out_width, out_height);
#endif
	if (!frame_behind())
		SDL_RenderPresent(renderer);
}

static void show_frame(void)
{
#ifdef SSRIDERS_CONSOLE
	console_overlay(&frame_drawn);    /* (the console's picture over the board's: tmnt-port's show_frame) */
#endif
	SDL_UpdateTexture(texture, NULL, frame_drawn.pixels, SSRIDERS_VIDEO_WIDTH * (int)sizeof(uint32_t));
	present();
}

static void toggle_full_screen(void)
{
	bool full;

#ifdef __SWITCH__
	return;    /* (a keyboard's F11 on the Switch: its screen is the window already) */
#endif
	full = !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN);
	SDL_SetWindowFullscreen(window, full);    /* (the desktop's own mode: SDL 3's full screen with no mode chosen) */
#ifdef SSRIDERS_CONSOLE
	console_settings.full_screen = full;
	console_settings.changed = true;
#endif
}

static void toggle_smooth(void)
{
#ifdef SSRIDERS_CONSOLE
	console_settings.pixels = (console_settings.pixels + 1) % PIXELS_KINDS;
	console_settings.changed = true;
#else
	smooth = !smooth;
#endif
}

static void toggle_integer_scale(void)
{
#ifdef SSRIDERS_CONSOLE
	console_settings.integer_scale = !console_settings.integer_scale;
	console_settings.changed = true;
#else
	integer_scale = !integer_scale;
#endif
}

/* VSYNC, which the arcade game always has (not with --fast, nor on a device, whose screen is the system's) */
static void apply_vsync(void)
{
#ifndef SSRIDERS_HANDHELD
#ifdef SSRIDERS_CONSOLE
	const bool wanted = console_settings.vsync && !fast;
#else
	const bool wanted = !fast;
#endif

	if (renderer && wanted != vsync_on)
		vsync_on = SDL_SetRenderVSync(renderer, wanted ? 1 : 0) ? wanted : false;
#endif
}

/* ---- the sound ---- */

/* The board's two channels (the YM2151's and the K053260's, mixed: ssriders/sound_board.h) into a stream on the
   default device, which SDL converts to what the device plays; the device asked for 1024 samples at a time */
static void open_audio(void)
{
	SDL_AudioSpec spec;

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
	{
		fprintf(stderr, "The sound cannot be opened: %s\n", SDL_GetError());
		return;
	}
	SDL_zero(spec);
	spec.format = SDL_AUDIO_S16;
	spec.channels = 2;
	spec.freq = (int)ssriders_sound_mix_rate();
	SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "1024");
	audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
	if (audio)
		SDL_ResumeAudioStreamDevice(audio);    /* (a stream's device starts paused) */
	else
		fprintf(stderr, "The sound cannot be opened: %s\n", SDL_GetError());
}

/* the frame's samples, unless the queue is already many frames ahead (a slow start, a pause); a queue that ran
   dry gets two frames of silence first, so the next frame's late start does not starve the device again */
static void queue_sound(void)
{
	static const int16_t silence[2048];
	size_t count;
	const int16_t *samples = ssriders_sound_mix(&count);
	const size_t bytes = count * sizeof(int16_t);    /* (count: the left and right values together) */
	int queued;

	if (!audio || !count || fast)
		return;
	queued = SDL_GetAudioStreamQueued(audio);
	if (queued > (int)(QUEUE_FRAMES_MAX * bytes))
		return;
	if (queued == 0)
		for (int frames = 0; frames < 2; frames++)
			SDL_PutAudioStreamData(audio, silence, (int)(bytes < sizeof(silence) ? bytes : sizeof(silence)));
	/* (console: OPTIONS > VOLUME, tmnt-port's queue_sound) */
	SDL_PutAudioStreamData(audio, samples, (int)bytes);
}

/* ---- the game controllers ---- */

static bool stick(SDL_Gamepad *pad, SDL_GamepadAxis axis, int sign)
{
	return pad && SDL_GetGamepadAxis(pad, axis) * sign > STICK_DEAD_ZONE;
}

#ifdef SSRIDERS_HANDHELD_KEYS
/* Anbernic's H700 handhelds: their buttons, a joystick SDL 2.0.12 (the stock firmware's) does not know, as a game
   controller's; MENU, its button 8, leaves the game as the firmware's other games */
#define HANDHELD_MENU_BUTTON 8

static const char *const device_mappings[] = {
	"19000000010000000100000000010000,ANBERNIC-keys,a:b0,b:b1,x:b3,y:b2,leftshoulder:b4,rightshoulder:b10,"
	"lefttrigger:b5,righttrigger:b11,back:b6,start:b7,guide:b8,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,"
	"leftx:a0,lefty:a1,rightx:a2,righty:a3,leftstick:b9,rightstick:b12,platform:Linux,",
};
#endif

#ifdef SSRIDERS_CONTROLLER_DB
/* SDL_GameControllerDB's mappings for this platform (ports/sdl/controllerdb, built in by CMakeLists.txt) */
extern const unsigned char ssriders_controller_db[];
extern const size_t ssriders_controller_db_size;
#endif

/* Text added at the end of a growing one (malloc's: the Anbernic's SDL 2.0.12 is linked by name only) */
static void add_text(char **text, size_t *length, const char *more, size_t count)
{
	char *grown = (char *)realloc(*text, *length + count + 1);

	if (!grown)
		return;
	memcpy(grown + *length, more, count);
	*length += count;
	grown[*length] = '\0';
	*text = grown;
}

static char *saves_folder(void);

#ifndef SSRIDERS_HANDHELD
/* gamecontrollerdb.txt, in the folder of what the game keeps or else beside the executable: the mappings of the
   game controllers SDL does not know (or knows wrong), a line each as SDL_GameControllerDB has them; its lines for
   this platform (or for none) at the end of 'text', without carriage returns */
static void add_mappings_file(char **text, size_t *length)
{
	char path[1024];
	char *saves = saves_folder();
	const char *folders[2];
	const char *platform = SDL_GetPlatform();

	folders[0] = saves;
	folders[1] = SDL_GetBasePath();    /* (SDL's own text: not freed) */
	for (int folder = 0; folder < 2; folder++)
	{
		FILE *file;
		char line[2048];
		int lines = 0;

		if (!folders[folder])
			continue;
		snprintf(path, sizeof(path), "%s" MAPPINGS_FILE, folders[folder]);
		if ((file = fopen(path, "r")) == NULL)
			continue;
		while (fgets(line, sizeof(line), file))
		{
			char *end = line + strlen(line), *field = strstr(line, "platform:");

			while (end > line && (end[-1] == '\n' || end[-1] == '\r'))
				*--end = '\0';
			if (line[0] == '\0' || line[0] == '#'
				|| (field && (strncmp(field + 9, platform, strlen(platform)) != 0 || field[9 + strlen(platform)] != ',')))
				continue;
			add_text(text, length, line, strlen(line));
			add_text(text, length, "\n", 1);
			lines++;
		}
		fclose(file);
		fprintf(stderr, "Game controllers: %s, %d mappings for %s\n", path, lines, platform);
		break;
	}
	SDL_free(saves);
}
#endif

/* The game controllers' mappings, a hint before SDL starts (SDL_HINT_GAMECONTROLLERCONFIG, which SDL reads before
   it looks for joysticks: a mapping added after SDL_Init leaves a joystick already plugged in a joystick, which the
   game does not take). SDL_GameControllerDB's for this platform built in, the Anbernic's own buttons, the
   environment's SDL_GAMECONTROLLERCONFIG (Steam's, in the games it starts), and last the player's
   gamecontrollerdb.txt, so that its lines go over the others for the same controller. The hint overrides the
   environment's, which SDL_GetHint takes over a hint of normal priority: the built-in lines and the file left out */
static void add_mappings(void)
{
	char *text = NULL;
	size_t length = 0;
	const char *environment = getenv(SDL_HINT_GAMECONTROLLERCONFIG);    /* (C's: the Anbernic's SDL by name only) */

#ifdef SSRIDERS_CONTROLLER_DB
	add_text(&text, &length, (const char *)ssriders_controller_db, ssriders_controller_db_size);
#endif
#ifdef SSRIDERS_HANDHELD_KEYS
	for (size_t mapping = 0; mapping < SDL_arraysize(device_mappings); mapping++)
	{
		add_text(&text, &length, device_mappings[mapping], strlen(device_mappings[mapping]));
		add_text(&text, &length, "\n", 1);
	}
#endif
	if (environment && environment[0])
	{
		add_text(&text, &length, environment, strlen(environment));
		add_text(&text, &length, "\n", 1);
		fprintf(stderr, "Game controllers: the environment's " SDL_HINT_GAMECONTROLLERCONFIG " too\n");
	}
#ifndef SSRIDERS_HANDHELD
	add_mappings_file(&text, &length);
#endif
	if (text)
		SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLERCONFIG, text, SDL_HINT_OVERRIDE);
	free(text);
}

/* What SDL finds of each joystick, in the log: its name, its GUID, whether it is a game controller and its mapping;
   and the first presses of keys and buttons, to tell a controller's button that comes as a key */
#define INPUT_LOG_PRESSES   48

static void log_joystick(SDL_JoystickID which)
{
	char guid_text[33];
	const SDL_GUID guid = SDL_GetJoystickGUIDForID(which);
	const char *name = SDL_GetJoystickNameForID(which);
	char *mapping;

	SDL_GUIDToString(guid, guid_text, sizeof(guid_text));
	mapping = SDL_GetGamepadMappingForGUID(guid);
	fprintf(stderr, "Joystick %d: %s, GUID %s, %s%s\n", (int)which, name ? name : "(no name)", guid_text,
		SDL_IsGamepad(which) ? "a game controller: " : "no game controller (no mapping)",
		SDL_IsGamepad(which) && mapping ? mapping : "");
	SDL_free(mapping);
}

static void log_press(const SDL_Event *event)
{
	static int presses;

	if (presses >= INPUT_LOG_PRESSES)
		return;
	if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat)
		fprintf(stderr, "Key %s (scancode %d)\n", SDL_GetKeyName(event->key.key), (int)event->key.scancode);
	else if (event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
		fprintf(stderr, "Game controller %d: %s\n", (int)event->gbutton.which,
			SDL_GetGamepadStringForButton((SDL_GamepadButton)event->gbutton.button));
	else if (event->type == SDL_EVENT_JOYSTICK_BUTTON_DOWN)
		fprintf(stderr, "Joystick %d: button %d\n", (int)event->jbutton.which, (int)event->jbutton.button);
	else
		return;
	if (++presses == INPUT_LOG_PRESSES)
		fprintf(stderr, "(no more presses in the log)\n");
}

/* A TV's remote, which SDL takes for a game controller (the Shield's, Android TV's, Fire TV's: "... Remote"); on
   Android also one by its buttons, whatever its name: a pad, OK (A) and back (Back), but no B and no Start (the
   Chromecast with Google TV's) */
static bool is_remote(SDL_Gamepad *pad)
{
	const char *name = SDL_GetGamepadName(pad);

	for (const char *at = name ? name : ""; *at; at++)
		if (SDL_strncasecmp(at, "remote", 6) == 0)
			return true;
#ifdef __ANDROID__
	if (!SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_EAST)
		&& !SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_START))
		return true;
#endif
	return false;
}

/* A game controller plugged in: the first player without one, but a game controller before a TV's remote */
static void controller_added(SDL_JoystickID which)
{
	for (int player = 0; player < PLAYERS; player++)
		if (!controllers[player])
		{
			controllers[player] = SDL_OpenGamepad(which);
			if (!controllers[player] || is_remote(controllers[player]))
				return;
			for (int before = 0; before < player; before++)
				if (is_remote(controllers[before]))
				{
					SDL_Gamepad *remote = controllers[before];

					controllers[before] = controllers[player];
					controllers[player] = remote;
					return;
				}
			return;
		}
}

#ifndef SSRIDERS_HANDHELD
/* The mouse's pointer, hidden over the game once it has stood still for two seconds; moving it shows it again */
#define POINTER_SHOWN_MS  2000u
static Uint64 pointer_moved;

static void pointer_event(const SDL_Event *event)
{
	if (event->type != SDL_EVENT_MOUSE_MOTION && event->type != SDL_EVENT_MOUSE_BUTTON_DOWN
		&& event->type != SDL_EVENT_MOUSE_WHEEL)
		return;
	pointer_moved = SDL_GetTicks();
	if (!SDL_CursorVisible())
		SDL_ShowCursor();
}

static void pointer_frame(void)
{
	if (SDL_GetTicks() - pointer_moved >= POINTER_SHOWN_MS && SDL_CursorVisible())
		SDL_HideCursor();
}
#else
#define pointer_event(event)
#define pointer_frame()
#endif

/* ---- the controls ---- */

static void read_events(void)
{
	SDL_Event event;

	pointer_frame();
	while (SDL_PollEvent(&event))
	{
		log_press(&event);
		pointer_event(&event);
#ifdef SSRIDERS_TOUCH
		touch_event(&event);
#endif
		switch (event.type)
		{
			case SDL_EVENT_QUIT:
				program_stop();    /* (back to main: the game runs on a task's stack) */
				return;
#ifdef SSRIDERS_HANDHELD_KEYS
			case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
				if (event.jbutton.button == HANDHELD_MENU_BUTTON)
				{
					program_stop();    /* (MENU leaves the game, as the firmware's other games) */
					return;
				}
				break;
#endif
			/* (console: the pause when the app goes to the background, CONTROLS waiting for a key or button, START,
			   Back and the volume keys: tmnt-port's read_events) */
			case SDL_EVENT_KEY_DOWN:
				if (event.key.repeat)
					break;
				if (event.key.key == SDLK_ESCAPE)
				{
					program_stop();
					return;
				}
				if (event.key.key == SDLK_F11
					|| (event.key.key == SDLK_RETURN && (event.key.mod & SDL_KMOD_ALT)))
					toggle_full_screen();
				if (event.key.key == SDLK_F3)
					toggle_smooth();
				if (event.key.key == SDLK_F4)
					toggle_integer_scale();
				break;
			case SDL_EVENT_JOYSTICK_ADDED:
				log_joystick(event.jdevice.which);
				break;
			case SDL_EVENT_GAMEPAD_ADDED:
				controller_added(event.gdevice.which);
				break;
			case SDL_EVENT_GAMEPAD_REMOVED:
				for (int player = 0; player < PLAYERS; player++)
					if (controllers[player]
						&& SDL_GetJoystickID(SDL_GetGamepadJoystick(controllers[player])) == event.gdevice.which)
					{
						SDL_CloseGamepad(controllers[player]);
						controllers[player] = NULL;
					}
				break;
			default:
				break;
		}
	}
}

/* the controls into the board's inputs, which it reads in the next frame (active low: a cleared bit is a pressed
   button): each player's keys and game controller (controls.ini), the left stick moving besides. The console version
   takes them its own way (tmnt-port's read_controls under TMNT_CONSOLE) */
static void read_controls(void)
{
	const bool *keys = SDL_GetKeyboardState(NULL);
	uint8_t coins = 0xFF;

	for (int player = 0; player < PLAYERS; player++)
	{
		SDL_Gamepad *pad = controllers[player];
		uint8_t pressed = 0;

		pressed |= controls_holds(player, pad, CONTROL_LEFT) || stick(pad, SDL_GAMEPAD_AXIS_LEFTX, -1)
			? SSRIDERS_LEFT : 0;
		pressed |= controls_holds(player, pad, CONTROL_RIGHT) || stick(pad, SDL_GAMEPAD_AXIS_LEFTX, 1)
			? SSRIDERS_RIGHT : 0;
		pressed |= controls_holds(player, pad, CONTROL_UP) || stick(pad, SDL_GAMEPAD_AXIS_LEFTY, -1)
			? SSRIDERS_UP : 0;
		pressed |= controls_holds(player, pad, CONTROL_DOWN) || stick(pad, SDL_GAMEPAD_AXIS_LEFTY, 1)
			? SSRIDERS_DOWN : 0;
		pressed |= controls_holds(player, pad, CONTROL_SHOOT) ? SSRIDERS_BUTTON1 : 0;
		pressed |= controls_holds(player, pad, CONTROL_JUMP) ? SSRIDERS_BUTTON2 : 0;
#ifdef SSRIDERS_TOUCH
		if (player == 0)
			pressed |= touch_controls();
#endif
		ssriders_board.players[player] = (uint8_t)~pressed;
		/* (a TV remote's Back is no coin) */
		if (controls_holds(player, pad && is_remote(pad) ? NULL : pad, CONTROL_COIN))
			coins &= (uint8_t)~(SSRIDERS_COIN1 << player);
	}
#ifdef SSRIDERS_TOUCH
	if (touch_start())
		coins &= (uint8_t)~SSRIDERS_COIN1;    /* (the touch screen's COIN) */
#endif
	if (keys[SDL_SCANCODE_9])
		coins &= (uint8_t)~SSRIDERS_SERVICE1;
	ssriders_board.coins = coins;
	ssriders_board.test_switch = keys[SDL_SCANCODE_F2] || service_held ? 0 : 1;    /* (active low: idle 1) */
}

/* ---- the frames ---- */

/* the video takes the scroll when VBLANK ends and draws the frame when it starts, before the board's events, as
   the headless game does */
static void on_vblank_end(void)
{
	ssriders_video_vblank_end();
}

static void on_vblank_start(void)
{
	ssriders_video_vblank_start(&frame_drawn);
}

static void wait_for_frame(void)
{
	const uint64_t frequency = SDL_GetPerformanceFrequency();
	const uint64_t period = frequency * FRAME_RATE_DENOMINATOR / FRAME_RATE_NUMERATOR;
	uint64_t now = SDL_GetPerformanceCounter();

	if (next_frame == 0 || now > next_frame + 4 * period)
		next_frame = now;    /* (behind by more than a few frames: the pace starts again from here) */
	next_frame += period;
	while ((now = SDL_GetPerformanceCounter()) < next_frame)
	{
		const uint64_t left_ns = (next_frame - now) * 1000000000ull / frequency;

		if (left_ns > 1000000ull)
			SDL_DelayNS(left_ns - 1000000ull);
	}
}

static void on_frame_done(void)
{
	read_events();
	if (script)
		ssriders_script_apply(script, ssriders_board.frame);
	else
		read_controls();
	/* (console: a script's controls put on their slots, a LAN game's, WIDE for the next frame: tmnt-port's
	   on_frame_done) */
	game_end_frame();
	queue_sound();
	if (hashes)
		fprintf(hashes, "%" PRIu64 " %016" PRIx64 "\n", ssriders_board.frame, ssriders_state_hash());
	if (video_hashes)
		fprintf(video_hashes, "%" PRIu64 " %016" PRIx64 "\n", ssriders_board.frame, ssriders_video_hash(&frame_drawn));
	if (sound_hashes)
		fprintf(sound_hashes, "%" PRIu64 " %016" PRIx64 " %016" PRIx64 "\n", ssriders_board.frame,
			ssriders_sound_samples_hash(), ssriders_sound_state_hash());
	show_frame();
#ifdef SSRIDERS_CONSOLE
	if (console_settings.changed)
	{
		console_settings.changed = false;
		apply_vsync();    /* (and the window, the settings kept: tmnt-port's apply_settings and save_settings) */
	}
	if (console_quit_requested())
	{
		program_stop();    /* (the pause, a LAN game's start and the boss rush's hurried frames: tmnt-port's here) */
		return;
	}
#endif
	if (script && script_frames && ssriders_board.frame >= script_frames)
		program_stop();
	else if (!fast)
		wait_for_frame();
}

/* ---- the start ---- */

/* The executable's folder (with its separator); the caller frees it (SDL_free) */
static char *base_folder(void)
{
	const char *base = SDL_GetBasePath();    /* (SDL's own text: a copy of it) */

	return base ? SDL_strdup(base) : NULL;
}

/* Where the game keeps what it writes (the first run's pack, the controls): beside the executable on Windows;
   elsewhere the user's own folder for the game (SDL_GetPrefPath), as the executable's may not be written. The caller
   frees it (SDL_free) */
static char *saves_folder(void)
{
#ifdef __SWITCH__
	return SDL_strdup(SWITCH_FOLDER "/");
#elif defined(__ANDROID__)
	return SDL_GetPrefPath("", PREF_NAME);    /* (the app's own folder, its internal storage) */
#elif defined(SDL_PLATFORM_IOS)
	return ios_documents();    /* (the app's Documents, the Files app's: the player can see and keep them) */
#elif defined(_WIN32) || defined(SSRIDERS_HANDHELD)
	return base_folder();    /* (a handheld's: the game's folder on its card) */
#else
	return SDL_GetPrefPath("", PREF_NAME);
#endif
}

/* The log into FILE_NAME.log in 'folder' (with its separator), the last runs' moved before it to FILE_NAME.1.log and
   FILE_NAME.2.log, the older ones dropped */
static void log_into(const char *folder)
{
	char path[1100], older[1100];

	for (int run = LOG_RUNS - 1; run > 0; run--)
	{
		snprintf(older, sizeof(older), "%s" FILE_NAME ".%d.log", folder, run);
		if (run > 1)
			snprintf(path, sizeof(path), "%s" FILE_NAME ".%d.log", folder, run - 1);
		else
			snprintf(path, sizeof(path), "%s" FILE_NAME ".log", folder);
		remove(older);
		rename(path, older);
	}
	snprintf(path, sizeof(path), "%s" FILE_NAME ".log", folder);
	if (freopen(path, "w", stderr))
		setvbuf(stderr, NULL, _IONBF, 0);
}

/* The log: on Windows a game started with nowhere for its standard error to go (from Explorer, not a terminal), and on
   Linux and macOS one whose standard error is not a terminal (a launcher's, the Finder's), writes it to FILE_NAME.log
   in the folder of what the game keeps: what stopped a game reaches the player, who can send it; on the Switch, which
   has no console (and SDL no message boxes there), always, in its folder on the SD card; on Android always, in the
   app's folder on the storage; on the Anbernic, where its launcher sends it. Each keeps the last runs' too */
static void open_log(void)
{
#ifdef __SWITCH__
	mkdir("sdmc:/switch", 0777);
	mkdir(SWITCH_FOLDER, 0777);
	log_into(SWITCH_FOLDER "/");
#elif defined(__ANDROID__)
	/* (Android's standard error goes nowhere: the log in the app's folder on the storage, Android/data/<the
	   app>/files, where the player can read it) */
	if (SDL_GetAndroidExternalStoragePath())
	{
		char folder[1100];

		snprintf(folder, sizeof(folder), "%s/", SDL_GetAndroidExternalStoragePath());
		log_into(folder);
	}
#elif defined(SDL_PLATFORM_IOS)
	{
		/* (an app's standard error reaches no one: the log in its Documents, where the player puts the ROM set and the
		   Files app shows it) */
		char *documents = ios_documents();

		log_into(documents ? documents : "");
		SDL_free(documents);
	}
#elif defined(_WIN32)
	if (_fileno(stderr) < 0)
	{
		char *saves = saves_folder();

		log_into(saves ? saves : "");
		SDL_free(saves);
	}
#elif !defined(SSRIDERS_HANDHELD)
	if (!isatty(fileno(stderr)))
	{
		char *saves = saves_folder();

		log_into(saves ? saves : "");
		SDL_free(saves);
	}
#endif
}

static bool exists(const char *path)
{
	FILE *probe = fopen(path, "rb");

	if (!probe)
		return false;
	fclose(probe);
	return true;
}

static void fail(const char *message)
{
	fprintf(stderr, "%s\n", message);
#ifdef __SWITCH__
	{
		/* (the Switch's SDL has no message box: libnx's text console, before any window, till + is pressed) */
		PadState pad;

		consoleInit(NULL);
		padConfigureInput(1, HidNpadStyleSet_NpadStandard);
		padInitializeDefault(&pad);
		printf("%s\n\n%s\n\nPress + to leave.\n", TITLE, message);
		while (appletMainLoop())
		{
			padUpdate(&pad);
			if (padGetButtonsDown(&pad) & HidNpadButton_Plus)
				break;
			consoleUpdate(NULL);
		}
		consoleExit(NULL);
	}
#else
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, message, NULL);
#endif
	exit(1);
}

#ifdef SSRIDERS_HANDHELD
/* A device's own folder, where the player puts the ROM set (or a pack) and the pack is made: the Switch's
   sdmc:/switch/ssriders/, the handheld's PORTS folder (beside the executable), Android's app folder on its storage
   (Android/data/<the app>/files/, where its log is), iOS's app's Documents. The caller frees it (SDL_free) */
static char *device_folder(void)
{
#ifdef __SWITCH__
	return SDL_strdup("sdmc:/switch/ssriders/");
#elif defined(__ANDROID__)
	const char *storage = SDL_GetAndroidExternalStoragePath();
	const size_t length = storage ? strlen(storage) + 2 : 1;
	char *folder = SDL_malloc(length);

	if (folder)
		snprintf(folder, length, "%s%s", storage ? storage : "", storage ? "/" : "");
	return folder;
#elif defined(SDL_PLATFORM_IOS)
	return ios_documents();
#else
	return base_folder();
#endif
}
#endif

#ifdef __ANDROID__
static const char no_pack_in_apk[] = "";    /* (load_apk_pack: the APK carries no pack, a release's) */

/* Android's pack, in the APK's assets: no file, so read whole through SDL's files and loaded from its bytes. NULL,
   no_pack_in_apk, or what is wrong. (The runtime has to hook the sound program's data after such a load, as its
   game_load does: ports/sdl/REPORT.md) */
static const char *load_apk_pack(void)
{
	static const game_assets_memory into[GAME_ASSETS_REGIONS] = {
		[GAME_ASSETS_SOUND] = { game_sound, NULL }, [GAME_ASSETS_TILES] = { game_tiles, NULL },
		[GAME_ASSETS_SPRITES] = { game_sprites, NULL }, [GAME_ASSETS_SAMPLES] = { game_samples, NULL },
		[GAME_ASSETS_EEPROM] = { game_eeprom, NULL } };
	SDL_IOStream *packed = SDL_IOFromFile(GAME_ASSETS_PACK_FILE, "rb");
	const Sint64 size = packed ? SDL_GetIOSize(packed) : -1;
	uint8_t *bytes = size > 0 ? malloc((size_t)size) : NULL;
	size_t got = 0;
	const char *problem;

	if (!packed)
		return no_pack_in_apk;
	while (bytes && got < (size_t)size)
	{
		/* (its bytes as the asset manager hands them: maybe fewer than asked for at a time) */
		const size_t now = SDL_ReadIO(packed, bytes + got, (size_t)size - got);

		if (now == 0)
			break;
		got += now;
	}
	SDL_CloseIO(packed);
	problem = !bytes || got != (size_t)size ? "the assets pack cannot be read"
		: game_assets_pack_load_bytes_into(bytes, got, into);
	free(bytes);
	return problem;
}
#endif

/* Whether the folder 'path' has the files every extraction writes now (an older, incomplete one is passed over) */
static bool assets_complete(const char *path)
{
	static const char *const needed[] = { "data/layout.txt", "tiles/tiles.txt", "sprites/sprites.txt",
		"sound_data/layout.txt", "eeprom.txt" };
	char probe[1200];

	for (size_t file = 0; file < sizeof(needed) / sizeof(needed[0]); file++)
	{
		snprintf(probe, sizeof(probe), "%s/%s", path, needed[file]);
		if (!exists(probe))
			return false;
	}
	return true;
}

/* 'assets' in 'base' (with its separator) or in a folder above it (build/bin's executable finds the repository's),
   else in the current folder: its path in 'found' */
static bool find_assets_folder(const char *base, char *found, size_t size)
{
	char folder[1024];

	snprintf(folder, sizeof(folder), "%s", base ? base : "");
	for (int up = 0; up <= 3 && folder[0]; up++)
	{
		size_t length = strlen(folder);

		snprintf(found, size, "%sassets", folder);
		if (assets_complete(found))
			return true;
		/* the folder above: drop the last name and its separator */
		if (folder[length - 1] == '/' || folder[length - 1] == '\\')
			folder[--length] = 0;
		while (length && folder[length - 1] != '/' && folder[length - 1] != '\\')
			folder[--length] = 0;
	}
	snprintf(found, size, "assets");
	return assets_complete(found);
}

/* The game's assets loaded from where 'found' says: the pack beside the executable (beside the .app on macOS) or in
   the folder of what the game keeps (a device's: its own folder, the Switch's romfs before); else the folder
   'assets' (find_assets_folder); else the first run's pack, made from the player's ROM set (first_run.c), as it is
   when a pack found cannot be loaded (another version's). '*problem': NULL, or what went wrong loading 'found'.
   false when the first run's window was closed before a ROM set came */
static bool find_assets(char *found, size_t size, const char **problem)
{
	const char *base = SDL_GetBasePath();    /* (SDL's own text: not freed) */
#ifdef SSRIDERS_HANDHELD
	char *own = device_folder();
#else
	char *own = saves_folder();
#endif
	char beside_app[1100], stale[400] = "";
	const bool in_app = app_folder(base, beside_app, sizeof(beside_app)) != 0;
	const char *places[4];
	size_t count = 0;
	bool ready = false;

	*problem = NULL;
#ifdef __SWITCH__
	places[count++] = "romfs:/";
#endif
	places[count++] = base ? base : "";
	if (in_app)
		places[count++] = beside_app;
	if (own && (!base || strcmp(base, own) != 0))
		places[count++] = own;
	for (size_t place = 0; place < count && !ready; place++)
	{
		snprintf(found, size, "%s" GAME_ASSETS_PACK_FILE, places[place]);
		if (!exists(found))
			continue;
		if ((*problem = game_load(found)) == NULL)
			ready = true;
		else
		{
			/* (another version's, or not whole: made again from the ROM set, unless a good one is further on) */
			fprintf(stderr, "%s: %s\n", found, *problem);
			snprintf(stale, sizeof(stale), "%s", *problem);
			*problem = NULL;
		}
	}
#ifdef SSRIDERS_HANDHELD
	if (!ready && find_assets_folder(own, found, size))
#else
	if (!ready && find_assets_folder(base, found, size))
#endif
	{
		*problem = game_load(found);
		ready = true;
	}
	if (!ready)
	{
		snprintf(found, size, "%s" GAME_ASSETS_PACK_FILE, own ? own : (base ? base : ""));
#ifdef SSRIDERS_HANDHELD
		{
			/* (no window to drop a set on: the set in the device's folder, or a message that says to put it there) */
			char trouble[700], message[1400];

			if (!first_run_found(rom_set_option, own, NULL, NULL, found, trouble, sizeof(trouble)))
			{
				if (trouble[0])
					fail(trouble);
				snprintf(message, sizeof(message), "No ROM set: put ssriders.zip or ssriders.7z (MAME's ssriders set, "
					"4 Players ver EAC) in "
#ifdef SDL_PLATFORM_IOS
					"this game's folder (in the Files app: On My iPhone or iPad > " TITLE ")"
#else
					"%s"
#endif
					", and start the game again. The first start takes the game's assets out of it (some seconds)."
#ifndef SDL_PLATFORM_IOS
					, own ? own : "the game's folder"
#endif
					);
				fail(message);
			}
		}
		*problem = game_load(found);
		ready = true;
#else
		if (first_run(TITLE, base, in_app ? beside_app : NULL, own, found, stale[0] ? stale : NULL, rom_set_option))
		{
			*problem = game_load(found);
			ready = true;
		}
#endif
	}
	if (ready && !*problem)
		fprintf(stderr, "Assets: %s\n", found);
	SDL_free(own);
	return ready;
}

static FILE *open_output(const char *path)
{
	FILE *file = fopen(path, "w");

	if (!file)
	{
		fprintf(stderr, "%s: cannot be written\n", path);
		exit(1);
	}
	return file;
}

int main(int argc, char **argv)
{
	char assets_path[1100];
	const char *assets = NULL;
	const char *pack_path = NULL;
	const char *script_path = NULL;
	const char *problem = NULL;
	bool service = false;
	bool loaded = false;
	char message[1600];

	for (int index = 1; index < argc; index++)
	{
		if (strcmp(argv[index], "--script") == 0 && index + 1 < argc)
			script_path = argv[++index];
		else if (strcmp(argv[index], "--fast") == 0)
			fast = true;
		else if (strcmp(argv[index], "--hashes") == 0 && index + 1 < argc)
			hashes = open_output(argv[++index]);
		else if (strcmp(argv[index], "--video-hashes") == 0 && index + 1 < argc)
			video_hashes = open_output(argv[++index]);
		else if (strcmp(argv[index], "--sound-hashes") == 0 && index + 1 < argc)
			sound_hashes = open_output(argv[++index]);
		else if (strcmp(argv[index], "--service") == 0)
			service = true;
		else if (strcmp(argv[index], "--assets") == 0 && index + 1 < argc)
			assets = argv[++index];
		else if (strcmp(argv[index], "--game") == 0 && index + 1 < argc)
			rom_set_option = argv[++index];
		else if (strcmp(argv[index], "--write-pack") == 0 && index + 1 < argc)
			pack_path = argv[++index];
		else
			fail(USAGE);
	}
#ifdef __SWITCH__
	/* (the assets pack in the game's romfs; its settings and its log on the SD card: the Switch has no console, and
	   SDL no message boxes there) */
	romfsInit();
#endif
	open_log();    /* (what the game says, its failures among them: the log, where the platform has no console) */
#ifdef __ANDROID__
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");    /* (back is the game's, never the end) */
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");          /* (fingers are the touch controls, not the mouse) */
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
#ifdef SDL_PLATFORM_IOS
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");          /* (fingers are the touch controls, not the mouse) */
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
	SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");     /* (dimmed, and a first swipe from the bottom only shows it) */
	SDL_SetHint(SDL_HINT_AUDIO_CATEGORY, "playback");       /* (AVAudioSession's playback: heard with the ringer off) */
#endif
	add_mappings();
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_EVENTS))
	{
		snprintf(message, sizeof(message), "The window cannot be opened: %s", SDL_GetError());
		fail(message);
	}
	{
		int mappings = 0;

		SDL_free(SDL_GetGamepadMappings(&mappings));
		fprintf(stderr, "SDL %d.%d.%d\n", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
			SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()));
		fprintf(stderr, "Game controllers: %d mappings\n", mappings);
	}
#ifdef SDL_PLATFORM_IOS
	SDL_AddEventWatch(ios_app_events, NULL);    /* (the background, as it comes: nothing drawn there) */
	SDL_DisableScreenSaver();                   /* (no dimming nor locking while a game controller plays) */
#endif
	if (!script_path)
	{
		/* (a script's controls are its own: no controls.ini read or written) */
		char *saves = saves_folder();
		char controls_path[1100];

		snprintf(controls_path, sizeof(controls_path), "%s" CONTROLS_FILE, saves ? saves : "");
		SDL_free(saves);
		controls_open(controls_path);
	}
	/* (console: its settings read here, tmnt-port's load_settings) */
#ifdef __ANDROID__
	if ((problem = load_apk_pack()) != no_pack_in_apk)
	{
		snprintf(assets_path, sizeof(assets_path), "the APK's " GAME_ASSETS_PACK_FILE);
		assets = assets_path;
		loaded = true;
	}
#endif
	if (!loaded)
	{
		if (assets)
			problem = game_load(assets);
		else
		{
			if (!find_assets(assets_path, sizeof(assets_path), &problem))
			{
				/* (the first run's window closed before a ROM set came) */
				SDL_Quit();
				return 0;
			}
			assets = assets_path;
		}
	}
	if (problem)
	{
		snprintf(message, sizeof(message), "The game's assets in %s cannot be read: %s", assets, problem);
		fail(message);
	}
	if (pack_path)
	{
		if ((problem = game_assets_pack_write(pack_path)) != NULL)
		{
			snprintf(message, sizeof(message), "%s: %s", pack_path, problem);
			fail(message);
		}
		SDL_Quit();
		return 0;
	}
	if (script_path)
	{
		char error[256];

		script = ssriders_script_load(script_path, error, sizeof(error));
		if (!script)
			fail(error);
		script_frames = ssriders_script_frames(script);
	}

#ifdef __SWITCH__
	/* (the Switch's screen, whole. OPENGL: devkitPro's SDL 3 loads EGL only for a window that asks for it) */
	window = SDL_CreateWindow(TITLE, 1280, 720, SDL_WINDOW_OPENGL);
#elif defined(SSRIDERS_HANDHELD_KEYS)
	window = SDL_CreateWindow(TITLE, 640, 480, SDL_WINDOW_FULLSCREEN);    /* (the handheld's, whole) */
#elif defined(__ANDROID__)
	/* (the phone's whole screen: full screen is SDL's immersive mode, the system's bars hidden) */
	window = SDL_CreateWindow(TITLE, 1280, 720, SDL_WINDOW_FULLSCREEN);
#elif defined(SDL_PLATFORM_IOS)
	/* (the whole screen at its own pixels, the status bar hidden (BORDERLESS)) */
	window = SDL_CreateWindow(TITLE, 1280, 720, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS
		| SDL_WINDOW_HIGH_PIXEL_DENSITY);
#else
	window = SDL_CreateWindow(TITLE, SSRIDERS_VIDEO_WIDTH * WINDOW_SCALE, SSRIDERS_VIDEO_HEIGHT * WINDOW_SCALE,
		SDL_WINDOW_RESIZABLE);
#endif
	/* (the platform's first renderer that starts, SDL's own in software the last of them: Direct3D 11 on Windows;
	   SDL_RENDER_DRIVER in the environment still chooses, and the log says which one came) */
	renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
	if (renderer)
		fprintf(stderr, "Renderer: %s\n", SDL_GetRendererName(renderer));
	texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING,
		SSRIDERS_VIDEO_WIDTH, SSRIDERS_VIDEO_HEIGHT) : NULL;
	if (!texture)
	{
		snprintf(message, sizeof(message), "The window cannot be opened: %s", SDL_GetError());
		fail(message);
	}
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
#ifdef SSRIDERS_TOUCH
	{
#ifdef __ANDROID__
		const char *base = "";    /* (the APK's assets, which SDL's files read by a relative path) */
#else
		const char *base = SDL_GetBasePath();
#endif

		touch_open(renderer, base ? base : "");
	}
#endif
	SDL_RaiseWindow(window);    /* (the keyboard's: after the first run's window closed, another may have had it) */

	if ((problem = game_reset(service, true)) != NULL)
	{
		snprintf(message, sizeof(message), "The game does not start: %s", problem);
		fail(message);
	}
	service_held = service;
	/* the window always draws, so the video is always on, as the headless game with --video-hashes */
	ssriders_video_reset();
	program_vblank_end = on_vblank_end;
	program_vblank_start = on_vblank_start;
#ifdef SSRIDERS_CONSOLE
	console_attach(SDL_GetBasePath());    /* (the menus' letters: tmnt-port's, and its prompts and apply_settings) */
#endif
	apply_vsync();
	open_audio();
	if (script)
		ssriders_script_apply(script, 0);
	program_frame_done = on_frame_done;
	program_run();
	/* (console: a LAN game's start, the board reset and program_run again: tmnt-port's) */

	if (hashes)
		fclose(hashes);
	if (video_hashes)
		fclose(video_hashes);
	if (sound_hashes)
		fclose(sound_hashes);
	ssriders_script_free(script);
	if (audio)
		SDL_DestroyAudioStream(audio);    /* (its device with it) */
	if (crt_overlay)
		SDL_DestroyTexture(crt_overlay);
	if (scaled)
		SDL_DestroyTexture(scaled);
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
#ifdef __SWITCH__
	romfsExit();
#endif
#ifdef __ANDROID__
	exit(0);    /* (the app's process ends with the game: Android would start the next one in it, as this one left it) */
#endif
	return 0;
}
