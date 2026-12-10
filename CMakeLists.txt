# Name:        CMakeLists.txt
# Description: build of the Sunset Riders runtime and its development tools
# Version:     0.6.0
# Created:     22-11-2026
# Modified:    10-12-2026
# Author:      Sebastian Toyos
cmake_minimum_required(VERSION 3.20)
project(ssriders C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Every executable lands in build/bin (SSRIDERS_BIN_DIR), whatever the generator or configuration
set(SSRIDERS_BIN_DIR ${CMAKE_SOURCE_DIR}/build/bin CACHE PATH "Where the executables go")
foreach(config IN ITEMS "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY${config} ${SSRIDERS_BIN_DIR})
endforeach()

if(MSVC)
	add_compile_options(/W3 /utf-8)
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# The board as the program sees it, its video (runtime/src/video.c: the K052109's layers, the K053244/K053245's
# sprites and the K053251, as MAME draws them), its sound chips and the control scripts
add_library(ssriders_runtime STATIC
	runtime/src/machine.c
	runtime/src/video.c
	runtime/src/sound.c
	runtime/src/k053260.c
	runtime/src/ym2151.c
	runtime/src/script.c
	runtime/src/game_data.c
	runtime/src/inflate.c
)
target_include_directories(ssriders_runtime PUBLIC runtime/include PRIVATE runtime/src)

# The ROM set's reader: only the development tools open the ROM
add_library(ssriders_rom_set STATIC runtime/src/rom_set.c)
target_link_libraries(ssriders_rom_set PUBLIC ssriders_runtime)
target_include_directories(ssriders_rom_set PRIVATE runtime/src)

# The Z80 sound program decompiled to C (src/sound/, tools/decompile_sound.py), compiled on its own as an object
# library
file(GLOB SSRIDERS_SOUND_PROGRAM CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/sound/*.c)
if(SSRIDERS_SOUND_PROGRAM)
	add_library(ssriders_sound_program OBJECT ${SSRIDERS_SOUND_PROGRAM})
	target_include_directories(ssriders_sound_program PRIVATE runtime/include ${CMAKE_SOURCE_DIR}/src/sound)
	if(MSVC)
		# (labels the structurer leaves unused, and the Z80's 8-bit values in narrower variables, as The Simpsons')
		target_compile_options(ssriders_sound_program PRIVATE /wd4102 /wd4244)
	endif()

	# The game's own sound board: that program on its timing model and the board's chips (runtime/src/sound_cpu.c,
	# sound_board.c, ssriders/sound_board.h; the YM2151 and the K053260 are ssriders_runtime's), as The Simpsons'
	# simpsons_sound
	add_library(ssriders_sound STATIC runtime/src/sound_cpu.c runtime/src/sound_board.c
		$<TARGET_OBJECTS:ssriders_sound_program>)
	target_include_directories(ssriders_sound PUBLIC runtime/include PRIVATE runtime/src ${CMAKE_SOURCE_DIR}/src/sound)
	target_link_libraries(ssriders_sound PUBLIC ssriders_runtime)

	# A development tool: the sound board alone on the commands kref wrote (kref --sound-commands), into a WAV and a
	# frame's hashes (runtime/src/sound_run.c). It reads the ROM set
	add_executable(ssriders_sound_run runtime/src/sound_run.c)
	target_link_libraries(ssriders_sound_run PRIVATE ssriders_sound ssriders_rom_set)
endif()

# The game: the decompiled 68000 program (src/, tools/decompile.py; SSRIDERS_DECOMPILED_DIR picks another copy) on
# its runtime (runtime/src/game_program.c: the frame, the interrupts, the TRAPs, the tables it reads by name), with
# the sound board, on the assets alone (game/assets.h: assets.c the program's data, assets_graphics.c the tiles,
# the sprites and the EEPROM, from PNG sheets (png.c), assets_sound.c the samples and the sound program's data,
# music.c its music from MIDI files; assets_pack.c over the shared module, tools/core/runtime/assets, loads them whole
# from the folder, from the pack or from the ROM set through assets_layout.c, and writes the pack).
# ports/headless runs it with no screen, a script's controls and a hash a frame, as kref writes them; its
# --assets-check reads the ROM set to compare the assets with it, and ssriders_assets_check compares the folder's
# pack with the ROM set's
set(SSRIDERS_DECOMPILED_DIR ${CMAKE_SOURCE_DIR}/src CACHE PATH "The game's C (tools/decompile.py)")
file(GLOB SSRIDERS_DECOMPILED CONFIGURE_DEPENDS ${SSRIDERS_DECOMPILED_DIR}/*.c ${SSRIDERS_DECOMPILED_DIR}/*/*.c)
list(FILTER SSRIDERS_DECOMPILED EXCLUDE REGEX "/sound/[^/]*\.c$")    # (the sound program's, tools/decompile_sound.py)
if(SSRIDERS_DECOMPILED AND TARGET ssriders_sound)
	include(${CMAKE_SOURCE_DIR}/tools/core/runtime/assets/assets.cmake)
	add_library(ssriders_game STATIC runtime/src/game_program.c runtime/src/assets.c runtime/src/assets_graphics.c
		runtime/src/assets_sound.c runtime/src/music.c runtime/src/png.c runtime/src/tasks.c runtime/src/game.c
		runtime/src/assets_pack.c runtime/src/assets_layout.c ${SSRIDERS_DECOMPILED})
	target_include_directories(ssriders_game PUBLIC runtime/include ${SSRIDERS_DECOMPILED_DIR} PRIVATE runtime/src)
	# (the ROM set's reader is the game's first run too: the assets straight from the set, through the layout)
	target_link_libraries(ssriders_game PUBLIC ssriders_runtime ssriders_sound ssriders_rom_set arcade_assets)
	if(MSVC)
		target_compile_options(ssriders_game PRIVATE /bigobj /wd4244 /wd4146)
	else()
		target_compile_options(ssriders_game PRIVATE -fno-strict-aliasing)
	endif()

	add_executable(ssriders_game_headless ports/headless/main.c)
	target_link_libraries(ssriders_game_headless PRIVATE ssriders_game ssriders_rom_set)

	# The assets pack's check (ports/headless/assets_check.c): the folder's pack and the ROM set's the same, byte for
	# byte; and the writer of runtime/src/assets_layout.c (--write-layout)
	add_executable(ssriders_assets_check ports/headless/assets_check.c)
	target_include_directories(ssriders_assets_check PRIVATE runtime/src)
	target_link_libraries(ssriders_assets_check PRIVATE ssriders_game arcade_assets_tool)

	# The game in a window (ports/sdl): SDL 3 from the system, or on Windows the development package unpacked in
	# build/downloads/sdl3, its library beside the executable. It opens no ROM set
	set(SSRIDERS_SDL3_UNPACKED "")
	if(WIN32)
		file(GLOB SSRIDERS_SDL3_UNPACKED ${CMAKE_SOURCE_DIR}/build/downloads/sdl3/SDL3-*/cmake)
	endif()
	find_package(SDL3 CONFIG QUIET HINTS ${SSRIDERS_SDL3_UNPACKED})
	if(SDL3_FOUND)
		add_executable(ssriders WIN32 ports/sdl/main.c)
		target_link_libraries(ssriders PRIVATE ssriders_game SDL3::SDL3)
		if(WIN32)
			add_custom_command(TARGET ssriders POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:ssriders>)
		endif()
	else()
		message(STATUS "No SDL 3: the window port (ssriders) is not built")
	endif()
endif()

find_package(Python3 COMPONENTS Interpreter)

# The reference tools: the original program on MAME's cores (tools/core/konami/reference). The sound board is
# ksound_053260's (MAME's Z80 at 8 MHz, its K053260 and ymfm's YM2151 at 3.579545 MHz, routed as tmnt2.cpp's
# ssriders does), and its video is kvideo_053245's (MAME's K052109, K053244/K053245 and K053251, drawn as tmnt2.cpp
# draws ssriders'). The game's own video (runtime/src/video.c) is compared with it through the picture hashes
# (kref --video-hashes against ssriders_game_headless --video-hashes: tools/check_scenarios.py --video), not inside
# kref (K_GAME_VIDEO OFF: its --video-check is TMNT's still), kref does not read its assets (game/assets.h has only the
# program's data so far: ssriders_game_headless --assets-check compares it), and the board has an EEPROM instead of
# DIP switches
option(SSRIDERS_REFERENCE_TOOLS "Build the MAME-based reference tools" ON)
if(SSRIDERS_REFERENCE_TOOLS)
	if(NOT Python3_FOUND)
		message(FATAL_ERROR "The reference tools need Python 3 (MAME's 68000 core is written by m68000gen.py)")
	endif()
	set(K_GAME_RUNTIME ssriders_rom_set)
	set(K_BOARD ssriders)
	set(K_VIDEO_CHIPS 053245)
	set(K_GAME_VIDEO OFF)
	# kref --graphics-uses: the reference's chips mark what they draw, with the work RAM's mode, the attract mode's
	# step, the game's scene and its step, and the stage at each use (tools/graphics_subjects.py)
	set(K_GRAPHICS_KEY 0x104001 0x104003 0x104005 0x104007 0x104300)
	set(K_SOUND_CHIPS 053260)
	set(K_SOUND_DEFINITIONS K_SOUND_CPU_CLOCK=SSRIDERS_SOUND_CPU_CLOCK
		K_MIX_FM0_LEFT=1.0f K_MIX_FM0_RIGHT=0.0f K_MIX_FM1_LEFT=0.0f K_MIX_FM1_RIGHT=1.0f K_MIX_PCM=0.7f)
	set(K_GAME_ASSETS OFF)
	# kref --timing frames, which the game's hashes compare with: instructions take no time, and the frames come
	# where the program waits (ssriders/frame.h). A kref built with it runs that way unless --timing cycles says
	# otherwise, and the scenarios' other measures (the code they run, the graphics they show) are at the board's
	# pace: so it is OFF by default, and ON in a build of its own, with its SSRIDERS_BIN_DIR
	option(SSRIDERS_FRAME_TIMING "Build kref with --timing frames, its default then (ssriders/frame.h)" OFF)
	set(K_GAME_FRAME_WAIT ${SSRIDERS_FRAME_TIMING})
	# (the boot waits for the test switch too: ssriders_frame_idle_at)
	set(K_SEVERAL_FRAME_WAITS ON)
	set(K_GAME_DIP OFF)
	# kref --sound-timing build/sound/timing.txt --sound-board-check FILE: the game's own sound board beside MAME's
	# under the same timing model, frame by frame. The check runs without the
	# game's assets, on ksound_053260's timing model for a Z80 with a clock of its own. OFF by default, as a kref
	# without src/sound/ has no board to compare
	option(SSRIDERS_SOUND_BOARD_CHECK "Link the game's own sound board into kref (--sound-board-check)" OFF)
	if(SSRIDERS_SOUND_BOARD_CHECK AND TARGET ssriders_sound)
		set(K_GAME_SOUND ssriders_sound)
	endif()
	include(${CMAKE_SOURCE_DIR}/tools/core/konami/reference/reference.cmake)
endif()
