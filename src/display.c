#ifndef DISPLAY_H
#define DISPLAY_H

#include "../game.h"
#include "resources.c"

#define RED COL(0xFF, 0x50, 0x50)
#define GREEN COL(0x50, 0xFF, 0x50)
#define BLUE COL(0x50, 0x50, 0xFF)

#define WHITE COL(0xFF, 0xFF, 0xFF)
#define BLACK COL(0x00, 0x00, 0x00)

#define YELLOW COL(0xFF, 0xFF, 0x00)
#define MAGENTA COL(0xFF, 0x00, 0xFF)

#define SKY COL(0x16, 0x1B, 0x36)

#define DISPLAY_WIDTH 800
#define DISPLAY_HEIGHT 600
#define DISPLAY_ASPECT ((float)DISPLAY_HEIGHT / DISPLAY_WIDTH)

#define FAR_PLANE 10000

typedef struct
{
	i32 x, y;
} vec2;

extern Color display[DISPLAY_WIDTH * DISPLAY_HEIGHT];
extern u32 depth_buffer[DISPLAY_WIDTH * DISPLAY_HEIGHT];

vec2 make_vec2(u32 x, u32 y);
void print_vec2(vec2 vec);

void clear_screen(Color color);
void put(u32 x, u32 y, Color c);
void put_checked(u32 x, u32 y, Color c);

void draw_image(Image img);
void draw_point(vec2 point, Color c);
void draw_line(vec2 p1, vec2 p2, Color color);
void draw_triangle(
    vec2 a, vec2 b, vec2 c,
    double az, double bz, double cz,
    u8 au, u8 av,
    u8 bu, u8 bv,
    u8 cu, u8 cv, Texture tex
);
void draw_fps(double fps);
void draw_text(vec2 pos, const char* message, size msg_len, Color color, u8 scale);
vec2 measure_text(const char* message, size msg_len, u8 scale);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "resources.c"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>

Color display[DISPLAY_WIDTH * DISPLAY_HEIGHT];
u32 depth_buffer[DISPLAY_WIDTH * DISPLAY_HEIGHT];

vec2 make_vec2(u32 x, u32 y)
{
	return (vec2){.x = x, .y = y};
}

void print_vec2(vec2 vec)
{
	printf("Vec2 {x: %d, y: %d}", vec.x, vec.y);
}

#define FAR_Z UINT32_MAX

void clear_screen(Color color)
{
	for (size i = 0; i < (DISPLAY_WIDTH * DISPLAY_HEIGHT); i++)
	{
		depth_buffer[i]	= FAR_Z;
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

void draw_image(Image img)
{
	int width = get_image_width(img), height = get_image_height(img);
	int factorx = DISPLAY_WIDTH / width;
	int factory = DISPLAY_HEIGHT / height;
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			Color color = *get_image_color(x, y, img);
			for (int dy = 0; dy < factory; dy++)
			{
				for (int dx = 0; dx < factorx; dx++)
				{
					put((x*factorx) + dx, (y*factory) + dy, color);
				}
			}
		}
	}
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
    vec2 a, vec2 b, vec2 c,
    double az, double bz, double cz,
    u8 au, u8 av,
    u8 bu, u8 bv,
    u8 cu, u8 cv, Texture tex
)
{
	int bbminx = max(0, min(min(a.x, b.x), c.x));
	int bbminy = max(0, min(min(a.y, b.y), c.y));
	int bbmaxx = min(DISPLAY_WIDTH, max(max(a.x, b.x), c.x));
	int bbmaxy = min(DISPLAY_HEIGHT, max(max(a.y, b.y), c.y));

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
			double z = alpha * az + beta * bz + gamma * cz;
			if (z > FAR_PLANE){
				continue;
			}
			else if (z > depth_buffer[y * DISPLAY_WIDTH + x])
			{
				continue;
			}
			depth_buffer[y * DISPLAY_WIDTH + x] = z;

			double inverse_z = 1.0 / (alpha / az + beta / bz + gamma / cz);
			u8 localx = min(15, (alpha * au / az + beta * bu / bz + gamma * cu / cz) * inverse_z);
			u8 localy = min(15, (alpha * av / az + beta * bv / bz + gamma * cv / cz) * inverse_z);
			col = get_texture_color(localx, localy, tex);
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

	char msg[10];
	snprintf(msg, sizeof(msg), "FPS: %04.0f", fps);
	draw_text(make_vec2(10, 10), msg, sizeof(msg), fps_color, 1);
}

void draw_text(vec2 pos, const char* message, size msg_len, Color color, u8 scale)
{
	i32 pen_x = pos.x - font_min_xoff * scale;
	i32 pen_y = pos.y - font_min_yoff * scale;
	
	for (size i = 0; i < msg_len; i++)
	{
		if (message[i] == '\0')
			return;

		bakedchar cdata = font_char_data[message[i] - font_first_char];

		for (int dy = cdata.y0; dy < cdata.y1; dy++)
		{
			for (int dx = cdata.x0; dx < cdata.x1; dx++)
			{
				u8 grey = font_data[dy * font_width + dx];
				if (grey == 0)
					continue;

				u32 x = pen_x + (dx - cdata.x0 + cdata.xoff) * scale;
				i32 y = pen_y + (dy - cdata.y0 + cdata.yoff) * scale;

				for (int scalex = 0; scalex < scale; scalex++)
				{
					for (int scaley = 0; scaley < scale; scaley++)
					{
						if (y + scaley < 0 || DISPLAY_HEIGHT < y + scaley) continue;
						if (x + scalex < 0 || DISPLAY_WIDTH  < x + scalex) continue;
						
						size pos = (y + scaley) * DISPLAY_WIDTH + x + scalex;
						display[pos].r = (display[pos].r * (255 - grey) + color.r * grey) / 255;
						display[pos].g = (display[pos].g * (255 - grey) + color.g * grey) / 255;
						display[pos].b = (display[pos].b * (255 - grey) + color.b * grey) / 255;
					}
				}
			}
		}
		pen_x += cdata.xadvance * scale;
	}
}

vec2 measure_text(const char* message, size msg_len, u8 scale)
{
    i32 width = 0;
    i32 height = 0;

    for (size i = 0; i < msg_len; i++)
    {
        if (message[i] == '\0')
            break;

        bakedchar cdata = font_char_data[message[i] - font_first_char];

        width += cdata.xadvance;

        i32 glyph_height = cdata.y1 - cdata.y0;

        if (glyph_height > height)
            height = glyph_height;
    }

    width *= scale;
    height *= scale;

    return (vec2){
        .x = width,
        .y = height
    };
}

#endif
