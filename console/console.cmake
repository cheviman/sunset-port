# Name:        console.cmake
# Description: build of the console version (Sunset Riders: Most Wanted Edition, console/PLAN.md), included by
#              CMakeLists.txt after the arcade's targets, whose sources and libraries it takes
# Version:     0.1.0
# Created:     10-12-2026
# Modified:    10-12-2026
# Author:      Sebastian Toyos

# The same game with the console's own versions of the functions console/replaced.txt lists (console/*.c,
# SSRIDERS_CONSOLE: their originals are the decompiled C's CONSOLE_ORIGINAL definitions, tools/decompile.py), a
# headless build of it for scripted checks (--actions) and its window
if(NOT TARGET ssriders_game)
	return()
endif()

# (VIDEO > WIDE is console/wide*.c's: while there is none, stub_wide.c stands in for it)
file(GLOB SSRIDERS_CONSOLE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/console/*.c)
file(GLOB SSRIDERS_WIDE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/console/wide*.c)
if(SSRIDERS_WIDE_SOURCES)
	list(REMOVE_ITEM SSRIDERS_CONSOLE_SOURCES ${CMAKE_SOURCE_DIR}/console/stub_wide.c)
endif()
if(PROJECT_VERSION)
	set(SSRIDERS_CONSOLE_VERSION ${PROJECT_VERSION})
else()
	set(SSRIDERS_CONSOLE_VERSION 0.1.0)
endif()

get_target_property(SSRIDERS_GAME_SOURCES ssriders_game SOURCES)
add_library(ssriders_console_game STATIC ${SSRIDERS_GAME_SOURCES} ${SSRIDERS_CONSOLE_SOURCES})
target_include_directories(ssriders_console_game PUBLIC runtime/include ${SSRIDERS_DECOMPILED_DIR} console
	PRIVATE runtime/src)
# (OPTIONS' menu shows the version: a testing build adds SSRIDERS_VERSION_SUFFIX from the environment)
target_compile_definitions(ssriders_console_game PUBLIC SSRIDERS_CONSOLE
	SSRIDERS_VERSION="${SSRIDERS_CONSOLE_VERSION}$ENV{SSRIDERS_VERSION_SUFFIX}")
target_link_libraries(ssriders_console_game PUBLIC ssriders_runtime ssriders_sound ssriders_rom_set arcade_assets)
if(MSVC)
	target_compile_options(ssriders_console_game PRIVATE /bigobj /wd4244 /wd4146)
else()
	target_compile_options(ssriders_console_game PRIVATE -fno-strict-aliasing)
endif()

# The pictures the console reads beside its executable: its splash, and the menus' letters (the window port's)
function(ssriders_console_files target)
	set(pictures ${CMAKE_SOURCE_DIR}/console/art/chevimanports.bmp)
	if(EXISTS ${CMAKE_SOURCE_DIR}/ports/sdl/font/font.bmp)
		list(APPEND pictures ${CMAKE_SOURCE_DIR}/ports/sdl/font/font.bmp)
	else()
		message(WARNING "No ports/sdl/font/font.bmp (the window port's): the menus of ${target} have no letters")
	endif()
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different ${pictures} $<TARGET_FILE_DIR:${target}>)
endfunction()

add_executable(ssriders_console_game_headless ports/headless/console_main.c)
target_link_libraries(ssriders_console_game_headless PRIVATE ssriders_console_game)
ssriders_console_files(ssriders_console_game_headless)

# The window: the arcade's own (ports/sdl) built on the console's game. Not part of the default build until
# ports/sdl takes the console's API (console.h): cmake --build ... --target ssriders_console
if(TARGET ssriders)
	get_target_property(SSRIDERS_WINDOW_SOURCES ssriders SOURCES)
	get_target_property(SSRIDERS_WINDOW_LIBRARIES ssriders LINK_LIBRARIES)
	list(TRANSFORM SSRIDERS_WINDOW_LIBRARIES REPLACE "^ssriders_game$" "ssriders_console_game")
	add_executable(ssriders_console WIN32 MACOSX_BUNDLE EXCLUDE_FROM_ALL ${SSRIDERS_WINDOW_SOURCES})
	target_link_libraries(ssriders_console PRIVATE ${SSRIDERS_WINDOW_LIBRARIES})
	ssriders_console_files(ssriders_console)
	if(WIN32 AND NOT SSRIDERS_STATIC_SDL)
		add_custom_command(TARGET ssriders_console POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:ssriders_console>)
	endif()
endif()
