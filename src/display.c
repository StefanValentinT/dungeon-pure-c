#ifndef DISPLAY_H
#define DISPLAY_H

#include "../game.h"
#include "vectors.c"

#define RED COL(0xFF, 0x50, 0x50)
#define GREEN COL(0x50, 0xFF, 0x50)
#define BLUE COL(0x50, 0x50, 0xFF)

#define WHITE COL(0xFF, 0xFF, 0xFF)
#define BLACK COL(0x00, 0x00, 0x00)

#define YELLOW COL(0xFF, 0xFF, 0x00)

#define DISPLAY_WIDTH 800
#define DISPLAY_HEIGHT 600
#define DISPLAY_LEN (DISPLAY_WIDTH * DISPLAY_HEIGHT)

extern Color display[DISPLAY_LEN];

typedef enum
{
	MONOGRAM,
	IOSEVKA
} Font;

void clear_screen(Color color);
void put(u32 x, u32 y, Color c);
void put_checked(u32 x, u32 y, Color c);

void draw_line(vec2 p1, vec2 p2, Color color);
void draw_triangle(vec2 a, vec2 b, vec2 c, Color color);
void draw_fps(double fps);
void draw_text(
    vec2 pos, const char* message, size msg_len, Color color, bool monochrome
);
void set_font(Font font);

#endif
#if __INCLUDE_LEVEL__ == 0

#include <stdio.h>

Color display[DISPLAY_WIDTH * DISPLAY_HEIGHT];

void clear_screen(Color color)
{
	for (size i = 0; i < DISPLAY_LEN; i++)
	{
		display[i] = color;
	}
}

void put(u32 x, u32 y, Color c)
{
	display[y * DISPLAY_WIDTH + x] = c;
}

void put_checked(u32 x, u32 y, Color c)
{
	if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT)
		return;
	put(x, y, c);
}

void draw_line(vec2 p1, vec2 p2, Color color)
{
	int dx = p2.x > p1.x ? p2.x - p1.x : p1.x - p2.x;
	int sx = p1.x < p2.x ? 1 : -1;
	int dy = p2.y > p1.y ? p1.y - p2.y : p2.y - p1.y;
	int sy = p1.y < p2.y ? 1 : -1;
	int error = dx + dy;
	int temp;

	while (true)
	{
		if (p1.x >= 0 && p1.x < DISPLAY_WIDTH && p1.y >= 0 && p1.y < DISPLAY_HEIGHT)
		{
			display[p1.y * DISPLAY_WIDTH + p1.x] = color;
		}

		temp = error * 2;
		if (temp >= dy)
		{
			if (p1.x == p2.x)
				return;
			error += dy;
			p1.x += sx;
		}
		if (temp <= dx)
		{
			if (p1.y == p2.y)
				return;
			error += dx;
			p1.y += sy;
		}
	}
}

i32 max(i32 a, i32 b)
{
	return a > b ? a : b;
}
i32 min(i32 a, i32 b)
{
	return a < b ? a : b;
}

double signed_triangle_area(int ax, int ay, int bx, int by, int cx, int cy)
{
	return .5 * ((by - ay) * (bx + ax) + (cy - by) * (cx + bx) + (ay - cy) * (ax + cx));
}

void draw_triangle(vec2 a, vec2 b, vec2 c, Color color)
{
	int bbminx = min(min(a.x, b.x), c.x);
	int bbminy = min(min(a.y, b.y), c.y);
	int bbmaxx = max(max(a.x, b.x), c.x);
	int bbmaxy = max(max(a.y, b.y), c.y);
	int area = signed_triangle_area(a.x, a.y, b.x, b.y, c.x, c.y);
	// for (int x = bbminx; x <= bbmaxx; x++)
	// {
	// 	for (int y = bbminy; y <= bbmaxy; y++)
	// 	{
	// 		double alpha = signed_triangle_area(x, y, b.x, b.y, c.x, c.y) / area;
	// 		double beta = signed_triangle_area(x, y, c.x, c.y, a.x, a.y) / area;
	// 		double gamma = signed_triangle_area(x, y, a.x, a.y, b.x, b.y) / area;
	// 		if (alpha < 0 || beta < 0 || gamma < 0)
	// 			continue;
	// 		put(x, y, color);
	// 	}
	// }
	draw_line(a, b, GREEN);
	draw_line(b, c, GREEN);
	draw_line(c, a, RED);
}

void draw_fps(double fps)
{
	Color fps_color;

	if (fps >= 60.0)
		fps_color = COL(0x00, 0xff, 0x00);
	else if (fps >= 30.0)
		fps_color = COL(0xff, 0xff, 0x00);
	else
		fps_color = COL(0xff, 0x00, 0x00);

	char msg[32];
	snprintf(msg, sizeof(msg), "FPS: %.1f", fps);
	draw_text(make_vec2(10, 10), msg, sizeof(msg), fps_color, false);
}

typedef struct
{
	i32 x0, y0, x1, y1, xoff, yoff;
	float xadvance;
} bakedchar;

static bakedchar* font_char_data;
static unsigned char* font_data;
static i32 font_width, font_height, font_first_char;
static i32 font_min_xoff, font_min_yoff;

void draw_text(
    vec2 pos, const char* message, size msg_len, Color color, bool monochrome
)
{
	i32 pen_x = pos.x - font_min_xoff;
	i32 pen_y = pos.y - font_min_yoff;
	Color temp;

	int threshold = monochrome ? 128 : 0;

	for (int i = 0; i < msg_len; i++)
	{
		if (message[i] == '\0')
			return;

		bakedchar cdata = font_char_data[message[i] - font_first_char];

		for (int dy = cdata.y0; dy < cdata.y1; dy++)
		{
			for (int dx = cdata.x0; dx < cdata.x1; dx++)
			{
				u8 grey = font_data[dy * font_width + dx];
				if (grey <= threshold)
					continue;

				u32 x = pen_x + (dx - cdata.x0 + cdata.xoff);
				u32 y = pen_y + (dy - cdata.y0 + cdata.yoff);

				size pos = y * DISPLAY_WIDTH + x;
				display[pos].r = (display[pos].r * (255 - grey) + color.r * grey) / 255;
				display[pos].g = (display[pos].g * (255 - grey) + color.g * grey) / 255;
				display[pos].b = (display[pos].b * (255 - grey) + color.b * grey) / 255;
			}
		}
		pen_x += cdata.xadvance;
	}
}

#include "iosevka.h"
#include "monogram.h"

void set_font(Font font)
{
	switch (font)
	{
	case MONOGRAM:
		font_width = monogram_WIDTH;
		font_height = monogram_HEIGHT;
		font_first_char = monogram_FIRST_CHAR;
		font_min_xoff = monogram_MIN_XOFF;
		font_min_yoff = monogram_MIN_YOFF;

		font_char_data = monogram_char_data;
		font_data = monogram_data;
		break;

	case IOSEVKA:
		font_width = iosevka_WIDTH;
		font_height = iosevka_HEIGHT;
		font_first_char = iosevka_FIRST_CHAR;
		font_min_xoff = iosevka_MIN_XOFF;
		font_min_yoff = iosevka_MIN_YOFF;

		font_char_data = iosevka_char_data;
		font_data = iosevka_data;
		break;
	}
}

#endif
