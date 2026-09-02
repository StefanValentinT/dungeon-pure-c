#ifndef DISPLAY_H
#define DISPLAY_H

#include "../game.h"

#define RED COL(0xFF, 0x50, 0x50)
#define GREEN COL(0x50, 0xFF, 0x50)
#define BLUE COL(0x50, 0x50, 0xFF)

#define WHITE COL(0xFF, 0xFF, 0xFF)
#define BLACK COL(0x00, 0x00, 0x00)

#define YELLOW COL(0xFF, 0xFF, 0x00)

#define DISPLAY_WIDTH 800
#define DISPLAY_HEIGHT 600
#define DISPLAY_LEN (DISPLAY_WIDTH * DISPLAY_HEIGHT)

typedef struct
{
	u32 x, y;
} vec2;

extern Color display[DISPLAY_LEN];

vec2 make_vec2(u32 x, u32 y);
void print_vec2(vec2 vec);

void clear_screen(Color color);
void put(u32 x, u32 y, Color c);
void put_checked(u32 x, u32 y, Color c);

void draw_point(vec2 point, Color c);
void draw_line(vec2 p1, vec2 p2, Color color);
void draw_triangle(
    vec2 a, vec2 b, vec2 c, double za, double zb, double zc, Color color, bool uv_flipped
);
void draw_fps(double fps);
void draw_text(vec2 pos, const char* message, size msg_len, Color color, bool monochrome);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "resources.c"
#include <stdio.h>

Color display[DISPLAY_WIDTH * DISPLAY_HEIGHT];

vec2 make_vec2(u32 x, u32 y)
{
	return (vec2){.x = x, .y = y};
}

void print_vec2(vec2 vec)
{
	printf("Vec2 {x: %d, y: %d}", vec.x, vec.y);
}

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

void draw_point(vec2 point, Color c)
{
	for (int dy = -3; dy <= 3; dy++)
	{
		for (int dx = -3; dx <= 3; dx++)
		{
			put_checked(point.x + dx, point.y + dy, c);
		}
	}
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

void draw_triangle(
    vec2 a, vec2 b, vec2 c, double za, double zb, double zc, Color color, bool uv_flipped
)
{
	int bbminx = min(min(a.x, b.x), c.x);
	int bbminy = min(min(a.y, b.y), c.y);
	int bbmaxx = max(max(a.x, b.x), c.x);
	int bbmaxy = max(max(a.y, b.y), c.y);

	u32 width = bbmaxx - bbminx;
	u32 height = bbmaxy - bbminy;

	int area = signed_triangle_area(a.x, a.y, b.x, b.y, c.x, c.y);
	const Color* col;
	for (int x = bbminx; x < bbmaxx; x++)
	{
		for (int y = bbminy; y < bbmaxy; y++)
		{
			double alpha = signed_triangle_area(x, y, b.x, b.y, c.x, c.y) / area;
			double beta = signed_triangle_area(x, y, c.x, c.y, a.x, a.y) / area;
			double gamma = signed_triangle_area(x, y, a.x, a.y, b.x, b.y) / area;

			if (alpha < 0 || beta < 0 || gamma < 0)
				continue;

			double inverse_z = alpha / za + beta / zb + gamma / zc;
			double localx, localy;
			if (!uv_flipped)
			{
				// a -> (1, 1)
				// b -> (1, 0)
				// c -> (0, 0)
				localy = (alpha / za) / inverse_z;
				localx = (localy) + ((beta / zb) / inverse_z);
			}
			else
			{
				// a -> (0, 0)
				// b -> (0, 1)
				// c -> (1, 1)
				localx = gamma / zc / inverse_z;
				localy = (beta / zb / inverse_z) + localx;
			}
			
			localx *= (width - 1);
			localy *= (height - 1);
			col = get_texture_color(localx, localy, width, height, GRASS_SIDE);
			if (col != NULL)
			{
				put(x, y, *col);
			}
		}
	}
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

void draw_text(vec2 pos, const char* message, size msg_len, Color color, bool monochrome)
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

#endif
