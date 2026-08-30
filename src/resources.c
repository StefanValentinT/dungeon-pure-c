#ifndef RESOURCES_H
#define RESOURCES_H

#include "../game.h"

typedef enum
{
	GRASS_SIDE,
} Texture;

const Color* get_texture_color(u32 x, u32 y, u32 destWidth, u32 destHeight, Texture tex);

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

const Color* get_texture_color(u32 x, u32 y, u32 destWidth, u32 destHeight, Texture tex)
{
	u32 tex_locy = y * GRASS_SIDE_HEIGHT / destHeight;
	u32 tex_locx = x * GRASS_SIDE_WIDTH / destWidth;
	u32 index = tex_locy * GRASS_SIDE_WIDTH + tex_locx;
	if (GRASS_SIDE_DATA_MASK[index] == 0)
	{
		return NULL;
	}
	else
	{
		return &GRASS_SIDE_DATA[index];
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
