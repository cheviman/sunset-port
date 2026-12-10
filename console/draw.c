/**
 *    Name:        draw.c
 *    Description: the console's own picture over the frame the video drew: the menu's letters from font.bmp with
 *                 their shadow, the ChevimanPorts splash, shaded and filled rectangles
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The letters are Kenney Mini's (Kenney, CC0: font.bmp beside the executable), with a shadow a pixel down and to
 *    the right. The splash is chevimanports.bmp, drawn centred on the board's 288x224 over black. Nothing of the
 *    game's tiles, palette or sprites is drawn here.
 */
#include "console_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FONT_FILE       "font.bmp"
#define SPLASH_FILE     "chevimanports.bmp"
#define FONT_FIRST      0x20
#define FONT_LAST       0x7E
#define FONT_ROW        16          /* characters of a row in the picture */
#define FONT_ROWS       6           /* rows of characters */
#define FONT_CELL       16          /* pixels: a character's cell */
#define FONT_SPACING    1           /* pixels between two characters, past the lit columns */
#define SPACE_WIDTH     4
#define SHADOW          0x000000u
#define BITMAP_HEADER   54          /* BITMAPFILEHEADER and BITMAPINFOHEADER */

#define WIDTH           SSRIDERS_VIDEO_WIDTH
#define HEIGHT          SSRIDERS_VIDEO_HEIGHT

/* ---- the picture's pixels ---- */

/* The picture's pixel at the board's x, y (WIDE's sides at x less than 0 and past WIDTH - 1) */
#define PIXEL(picture, x, y)     ((picture)->pixels[(y) * (picture)->stride + (picture)->left + (x)])
#define PICTURE_FIRST(picture)   (-(picture)->left)
#define PICTURE_END(picture)     (WIDTH + (picture)->right)

/* ---- the BMPs ---- */

static uint32_t read_le(const uint8_t *bytes, int count)
{
	uint32_t value = 0u;

	for (int index = count - 1; index >= 0; index--)
		value = value << 8 | bytes[index];
	return value;
}

/* folder's 'name', an uncompressed 24 or 32-bit BMP no larger than most_width x most_height, as 0x00RRGGBB, its top
   row first; NULL when it is not there or is something else */
static uint32_t *read_bmp(const char *folder, const char *name, int most_width, int most_height, int *width,
	int *height)
{
	char path[1100];
	uint8_t header[BITMAP_HEADER];
	uint8_t *row = NULL;
	uint32_t *pixels = NULL;
	uint32_t offset;
	int bytes, stride;
	bool bottom_up, whole = false;
	FILE *input;

	snprintf(path, sizeof(path), "%s%s", folder ? folder : "", name);
	if ((input = fopen(path, "rb")) == NULL)
		return NULL;
	if (fread(header, 1, sizeof(header), input) != sizeof(header) || header[0] != 'B' || header[1] != 'M')
		goto done;
	offset = read_le(&header[10], 4);
	*width = (int)read_le(&header[18], 4);
	*height = (int)(int32_t)read_le(&header[22], 4);
	bytes = (int)read_le(&header[28], 2) / 8;
	bottom_up = *height > 0;
	*height = abs(*height);
	if ((bytes != 3 && bytes != 4) || read_le(&header[30], 4) != 0u || *width <= 0 || *width > most_width
		|| *height <= 0 || *height > most_height || fseek(input, (long)offset, SEEK_SET) != 0)
		goto done;
	stride = (*width * bytes + 3) & ~3;
	row = malloc((size_t)stride);
	pixels = malloc((size_t)*width * (size_t)*height * sizeof(*pixels));
	if (!row || !pixels)
		goto done;
	for (int line = 0; line < *height; line++)
	{
		const int y = bottom_up ? *height - 1 - line : line;

		if (fread(row, 1, (size_t)stride, input) != (size_t)stride)
			goto done;
		for (int x = 0; x < *width; x++)
			pixels[y * *width + x] = read_le(&row[x * bytes], 3);
	}
	whole = true;
done:
	fclose(input);
	free(row);
	if (!whole)
	{
		free(pixels);
		return NULL;
	}
	return pixels;
}

/* ---- font.bmp ---- */

static struct
{
	bool loaded;
	uint8_t lit[FONT_ROWS * FONT_CELL][FONT_ROW * FONT_CELL];   /* the picture's pixels: a character's or not */
	int widths[FONT_LAST - FONT_FIRST + 1];
	int top;                    /* the first lit row of a capital, in its cell */
} font;

bool draw_load_font(const char *folder)
{
	int width = 0, height = 0;
	uint32_t *pixels = read_bmp(folder, FONT_FILE, FONT_ROW * FONT_CELL, FONT_ROWS * FONT_CELL, &width, &height);

	if (!pixels)
		return false;
	memset(&font, 0, sizeof(font));
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			font.lit[y][x] = pixels[y * width + x] != 0u;
	free(pixels);
	/* each character as wide as its last lit column; the capitals' first lit row */
	font.top = FONT_CELL;
	for (int index = 0; index <= FONT_LAST - FONT_FIRST; index++)
	{
		const int left = (index % FONT_ROW) * FONT_CELL, top = (index / FONT_ROW) * FONT_CELL;

		for (int y = 0; y < FONT_CELL; y++)
			for (int x = 0; x < FONT_CELL; x++)
				if (font.lit[top + y][left + x])
				{
					if (x + 1 > font.widths[index])
						font.widths[index] = x + 1;
					if (index + FONT_FIRST >= 'A' && index + FONT_FIRST <= 'Z' && y < font.top)
						font.top = y;
				}
	}
	font.widths[0] = SPACE_WIDTH;
	if (font.top == FONT_CELL)
		font.top = 0;
	font.loaded = true;
	return true;
}

int draw_text_width(const char *text, int scale)
{
	int width = 0;

	if (!font.loaded)
		return 0;
	for (; *text; text++)
		if (*text >= FONT_FIRST && *text <= FONT_LAST)
			width += (font.widths[*text - FONT_FIRST] + FONT_SPACING) * scale;
	return width > 0 ? width - FONT_SPACING * scale : 0;
}

static void letters(console_picture *picture, int x, int y, int scale, uint32_t colour, const char *text)
{
	for (; *text; text++)
	{
		int index, left, top;

		if (*text < FONT_FIRST || *text > FONT_LAST)
			continue;
		index = *text - FONT_FIRST;
		left = (index % FONT_ROW) * FONT_CELL;
		top = (index / FONT_ROW) * FONT_CELL;
		for (int row = font.top; row < FONT_CELL; row++)
			for (int column = 0; column < font.widths[index]; column++)
				if (font.lit[top + row][left + column])
					draw_fill(picture, x + column * scale, y + (row - font.top) * scale, scale, scale, colour);
		x += (font.widths[index] + FONT_SPACING) * scale;
	}
}

void draw_text(console_picture *picture, int x, int y, int scale, uint32_t colour, const char *text)
{
	if (!font.loaded)
		return;
	letters(picture, x + 1, y + 1, scale, SHADOW, text);
	letters(picture, x, y, scale, colour, text);
}

void draw_text_centred(console_picture *picture, int y, int scale, uint32_t colour, const char *text)
{
	const int visible = PICTURE_END(picture) - PICTURE_FIRST(picture);

	draw_text(picture, PICTURE_FIRST(picture) + (visible - draw_text_width(text, scale)) / 2, y, scale, colour, text);
}

/* ---- rectangles ---- */

static uint32_t dimmed(uint32_t colour, int keep)
{
	const uint32_t red = ((colour >> 16) & 0xFFu) * (uint32_t)keep >> 8;
	const uint32_t green = ((colour >> 8) & 0xFFu) * (uint32_t)keep >> 8;
	const uint32_t blue = (colour & 0xFFu) * (uint32_t)keep >> 8;

	return red << 16 | green << 8 | blue;
}

void draw_shade(console_picture *picture, int x, int y, int width, int height, int keep)
{
	const int first = x < PICTURE_FIRST(picture) ? PICTURE_FIRST(picture) : x;
	const int end = x + width > PICTURE_END(picture) ? PICTURE_END(picture) : x + width;

	for (int row = y < 0 ? 0 : y; row < y + height && row < HEIGHT; row++)
		for (int column = first; column < end; column++)
			PIXEL(picture, column, row) = dimmed(PIXEL(picture, column, row), keep);
}

void draw_fill(console_picture *picture, int x, int y, int width, int height, uint32_t colour)
{
	const int first = x < PICTURE_FIRST(picture) ? PICTURE_FIRST(picture) : x;
	const int end = x + width > PICTURE_END(picture) ? PICTURE_END(picture) : x + width;

	for (int row = y < 0 ? 0 : y; row < y + height && row < HEIGHT; row++)
		for (int column = first; column < end; column++)
			PIXEL(picture, column, row) = colour;
}

/* ---- chevimanports.bmp ---- */

static struct
{
	uint32_t *pixels;
	int width, height;
} splash;

bool draw_load_splash(const char *folder)
{
	free(splash.pixels);
	splash.pixels = read_bmp(folder, SPLASH_FILE, WIDTH, HEIGHT, &splash.width, &splash.height);
	return splash.pixels != NULL;
}

void draw_splash(console_picture *picture, int brightness)
{
	draw_fill(picture, PICTURE_FIRST(picture), 0, PICTURE_END(picture) - PICTURE_FIRST(picture), HEIGHT, 0x000000u);
	if (!splash.pixels)
		return;
	for (int y = 0; y < splash.height; y++)
		for (int x = 0; x < splash.width; x++)
			PIXEL(picture, (WIDTH - splash.width) / 2 + x, (HEIGHT - splash.height) / 2 + y) =
				dimmed(splash.pixels[y * splash.width + x], brightness);
}
