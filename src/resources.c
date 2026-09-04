#ifndef RESOURCES_H
#define RESOURCES_H

#include "../game.h"

typedef enum
{
	GRASS_SIDE,
	GRASS_BOTTOM,
	GRASS_TOP
} Texture;

const Color* get_texture_color(u8 x, u8 y, Texture tex);

typedef enum
{
	SPLASH2_IMAGE,
} Image;

const Color* get_image_color(u32 x, u32 y, Image img);
int get_image_width(Image img);
int get_image_height(Image img);
 
typedef enum
{
	MONOGRAM,
	IOSEVKA
} Font;

typedef struct
{
	i32 x0, y0, x1, y1, xoff, yoff;
	float xadvance;
} bakedchar;

extern bakedchar* font_char_data;
extern u8* font_data;
extern i32 font_width, font_height, font_first_char;
extern i32 font_min_xoff, font_min_yoff;

void set_font(Font font);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "texture_grass_side.h"
#include "texture_grass_top.h"
#include "texture_grass_bottom.h"

#include "display.c"

const Color* get_texture_color(u8 x, u8 y, Texture tex)
{
	u32 index;
	switch (tex)
	{
	case  GRASS_SIDE:
		index = y * GRASS_SIDE_WIDTH + x;
		if (GRASS_SIDE_DATA_MASK[index] == 0)
			return NULL;
		else
			return &GRASS_SIDE_DATA[index];
			
	case GRASS_TOP:
		index = y * GRASS_TOP_WIDTH + x;
		if (GRASS_TOP_DATA_MASK[index] == 0)
			return NULL;
		else
			return &GRASS_TOP_DATA[index];
			
	case GRASS_BOTTOM:
		index = y * GRASS_BOTTOM_WIDTH + x;
		if (GRASS_BOTTOM_DATA_MASK[index] == 0)
			return NULL;
		else
			return &GRASS_BOTTOM_DATA[index];
	}
	return NULL;
}

#include "image_splash2.h"

static_assert(DISPLAY_WIDTH  % IMAGE_SPLASH2_WIDTH  == 0);
static_assert(DISPLAY_HEIGHT % IMAGE_SPLASH2_HEIGHT == 0);

const Color* get_image_color(u32 x, u32 y, Image img)
{
	switch (img)
	{
		case SPLASH2_IMAGE:
			return &IMAGE_SPLASH2_DATA[y * IMAGE_SPLASH2_WIDTH + x];
	}
}

int get_image_width(Image img)
{
	switch (img)
	{
		case SPLASH2_IMAGE:
			return IMAGE_SPLASH2_WIDTH;
	}
}

int get_image_height(Image img)
{
	switch (img)
	{
		case SPLASH2_IMAGE:
			return IMAGE_SPLASH2_HEIGHT;
	}
}


bakedchar* font_char_data;
u8* font_data;
i32 font_width, font_height, font_first_char;
i32 font_min_xoff, font_min_yoff;

#include "font_iosevka.h"
#include "font_monogram.h"

void set_font(Font font)
{
	switch (font)
	{
	case MONOGRAM:
		font_width = MONOGRAM_WIDTH;
		font_height = MONOGRAM_HEIGHT;
		font_first_char = MONOGRAM_FIRST_CHAR;
		font_min_xoff = MONOGRAM_MIN_XOFF;
		font_min_yoff = MONOGRAM_MIN_YOFF;

		font_char_data = (bakedchar*)MONOGRAM_CHAR_DATA;
		font_data = (u8*)MONOGRAM_DATA;
		break;

	case IOSEVKA:
		font_width = IOSEVKA_WIDTH;
		font_height = IOSEVKA_HEIGHT;
		font_first_char = IOSEVKA_FIRST_CHAR;
		font_min_xoff = IOSEVKA_MIN_XOFF;
		font_min_yoff = IOSEVKA_MIN_YOFF;

		font_char_data = (bakedchar*)IOSEVKA_CHAR_DATA;
		font_data = (u8*)IOSEVKA_DATA;
		break;
	}
}

#endif
