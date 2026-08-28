#include "../game.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "font.c"

#define FPS 60
#define DISPLAY_WIDTH 800
#define DISPLAY_HEIGHT 600
#define DISPLAY_LEN (DISPLAY_WIDTH * DISPLAY_HEIGHT)

#define AUDIO_SAMPLE_RATE 44100
static_assert(AUDIO_SAMPLE_RATE % FPS == 0, "Audio sample rate must be divisible by fps.");
#define AUDIO_CHANNELS 2
#define AUDIO_FRAMES (AUDIO_SAMPLE_RATE / FPS)
#define AUDIO_CAPACITY (AUDIO_FRAMES * AUDIO_CHANNELS)

static Color display[DISPLAY_WIDTH * DISPLAY_HEIGHT];
static i16 audio[AUDIO_CAPACITY];
static bool lockMouseOnNextFrame = false;

typedef struct
{
	i32 x, y;
} vec2;

typedef struct
{
	i32 x, y, z;
} vec3;

typedef struct
{
	double x, y, z;
} vec3f;

vec3 make_vec3(i32 x, i32 y, i32 z) { return (vec3){.x = x, .y = y, .z = z}; }
vec3f make_vec3f(double x, double y, double z) { return (vec3f){.x = x, .y = y, .z = z}; }
vec2 make_vec2(i32 x, i32 y) { return (vec2){.x = x, .y = y}; }

void print_vec3(vec3 vec) { printf("Vec3 {x: %d, y: %d, z. %d}", vec.x, vec.y, vec.z); }
void print_vec3f(vec3f vec) { printf("Vec3 {x: %f, y: %f, z. %f}", vec.x, vec.y, vec.z); }
void print_vec2(vec2 vec) { printf("Vec2 {x: %d, y: %d}", vec.x, vec.y); }

static double vec3_dot(vec3f a, vec3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static vec3f vec3_cross(vec3f a, vec3f b)
{
	return make_vec3f(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static vec3f vec3_add(vec3f a, vec3f b) { return make_vec3f(a.x + b.x, a.y + b.y, a.z + b.z); }

static vec3f vec3_scale(vec3f v, double s) { return make_vec3f(v.x * s, v.y * s, v.z * s); }

static vec3f vec3_normalize(vec3f v)
{
	double length = sqrt(vec3_dot(v, v));

	return vec3_scale(v, 1.0 / length);
}

#define CAMERA_SPEED 1000

static struct
{
	vec3f pos;
	vec3f forward;
	vec3f right;
	vec3f up;
} cam;

vec3 camera_movement;

Game game_init()
{
	cam.pos = make_vec3f(0.0, 0.0, -1.0);
	cam.forward = make_vec3f(0, 0, 1);
	cam.right = make_vec3f(1, 0, 0);
	cam.up = make_vec3f(0, 1, 0);

	camera_movement = make_vec3(0, 0, 0);

	for (size i = 0; i < DISPLAY_LEN; i++)
	{
		display[i] = COL(0x87, 0xce, 0xfa);
	}

	for (size i = 0; i < AUDIO_CAPACITY; i++)
	{
		audio[i] = 1000;
	}

	return (Game){
	    .fps = FPS,

	    .lockMouseOnNextFrame = &lockMouseOnNextFrame,

	    .display = display,
	    .displayHeight = DISPLAY_HEIGHT,
	    .displayWidth = DISPLAY_WIDTH,

	    .audio = audio,
	    .audioSampleRate = AUDIO_SAMPLE_RATE,
	    .audioChannels = AUDIO_CHANNELS,
	};
}

void audio_update()
{
	static double phase = 0.0;

	const double frequency = 440.0;
	const double sampleRate = AUDIO_SAMPLE_RATE;

	for (u32 frame = 0; frame < AUDIO_FRAMES; frame++)
	{
		i16 sample = (i16)(sin(phase) * 10000);

		audio[frame * 2 + 0] = sample;
		audio[frame * 2 + 1] = sample;

		phase += 2.0 * M_PI * frequency / sampleRate;

		if (phase >= 2.0 * M_PI)
			phase -= 2.0 * M_PI;
	}
}

void clear_screen()
{
	for (size i = 0; i < DISPLAY_LEN; i++)
	{
		display[i] = COL(0x87, 0xce, 0xfa);
	}
}

void render_text(int x, int y, char* text, int scale, Color color)
{
	for (; *text != '\0'; text++)
	{
		for (int gX = 0; gX < 6; gX++)
		{
			for (int gY = 0; gY < 6; gY++)
			{
				if (glyphs[*text][gY][gX] == 1)
				{
					for (int sX = 0; sX < scale; sX++)
					{
						for (int sY = 0; sY < scale; sY++)
						{
							int px = x + gX * scale + sX;
							int py = y + gY * scale + sY;
							if (px >= 0 && px < DISPLAY_WIDTH && py >= 0 && py < DISPLAY_HEIGHT)
							{
								display[py * DISPLAY_WIDTH + px] = color;
							}
						}
					}
				}
			}
		}
		x += 5 * scale;
	}
}

double dist(int ax, int ay, int bx, int by) { return sqrt(pow(ax - bx, 2) + pow(ay - by, 2)); }

bool sdf_rectangle(int originX, int originY, int width, int height, int x, int y)
{
	return (x <= originX + width) && (originX <= x) && (y <= originY + height) && (originY <= y);
}

static size inline vec_to_pos(vec2 vec) { return vec.y * DISPLAY_WIDTH + vec.x; }

void render_point(vec2 p)
{
	if (p.x - 3 < 0 || p.x + 3 > DISPLAY_WIDTH)
		return;
	if (p.y - 3 < 0 || p.y + 3 > DISPLAY_HEIGHT)
		return;

	p.x -= 3;
	p.y -= 3;
	for (int dx = 0; dx < 6; dx++)
	{
		for (int dy = 0; dy < 6; dy++)
		{
			display[vec_to_pos((vec2){p.x + dx, p.y + dy})] = COL(1, 1, 1);
		}
	}
}

void render_line(vec2 p1, vec2 p2)
{
	int dx = abs(p2.x - p1.x);
	int sx = p1.x < p2.x ? 1 : -1;
	int dy = -abs(p2.y - p1.y);
	int sy = p1.y < p2.y ? 1 : -1;
	int error = dx + dy;
	int temp;

	while (true)
	{
		if (p1.x >= 0 && p1.x < DISPLAY_WIDTH && p1.y >= 0 && p1.y < DISPLAY_HEIGHT)
		{
			display[p1.y * DISPLAY_WIDTH + p1.x] = COL(0, 0, 0);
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

vec2 projection(vec3 v)
{
	vec3f p = make_vec3f(v.x - cam.pos.x, v.y - cam.pos.y, v.z - cam.pos.z);

	double x = vec3_dot(p, cam.right);
	double y = vec3_dot(p, cam.up);
	double z = vec3_dot(p, cam.forward);

	if (z <= 0.001)
		return make_vec2(-1, -1);

	const double f = DISPLAY_WIDTH * 0.5;

	return make_vec2((i32)(x * f / z) + DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2 - (i32)(y * f / z));
}

int change = 0;
int dir = 1;
void game_update(float dt)
{
	clear_screen();

	const double speed = CAMERA_SPEED * dt;

	vec3f forward = cam.forward;
	forward.y = 0;
	forward = vec3_normalize(forward);

	cam.pos.x += (forward.x * camera_movement.z + cam.right.x * camera_movement.x) * speed;
	cam.pos.z += (forward.z * camera_movement.z + cam.right.z * camera_movement.x) * speed;
	cam.pos.y += camera_movement.y * speed;

	camera_movement.x = 0;
	camera_movement.y = 0;
	camera_movement.z = 0;

	// audio_update();

	double fps = 1.0 / dt;

	Color fps_color;

	if (fps >= 60.0)
		fps_color = COL(0x00, 0xff, 0x00);
	else if (fps >= 30.0)
		fps_color = COL(0xff, 0xff, 0x00);
	else
		fps_color = COL(0xff, 0x00, 0x00);

	char msg[32];
	snprintf(msg, sizeof(msg), "fps: %.1f", fps);
	render_text(10, 10, msg, 3, fps_color);
	printf("%s\n", msg);

	change += dir;
	if (change >= 100)
	{
		dir = -1;
	}
	else if (change <= 0)
	{
		dir = +1;
	}

	vec3 a = make_vec3(-100, -80, 900);
	vec3 b = make_vec3(100, -80, 300);
	vec3 c = make_vec3(0, 100, 300);

	vec2 screenA = projection(a);
	vec2 screenB = projection(b);
	vec2 screenC = projection(c);

	render_point(screenA);
	render_point(screenB);
	render_point(screenC);

	render_line(screenA, screenB);
	render_line(screenB, screenC);
	render_line(screenC, screenA);
}

void game_key_up(Key key)
{
	// TODO("KEY UP");
}

void game_key_down(Key key)
{
	switch (key)
	{
	case KeyEsc:
		lockMouseOnNextFrame = false;
		break;
	case KeyW:
		camera_movement.z = 1;
		break;
	case KeyS:
		camera_movement.z = -1;
		break;
	case KeyD:
		camera_movement.x = 1;
		break;
	case KeyA:
		camera_movement.x = -1;
		break;
	case KeySpace:
		camera_movement.y = 1;
		break;
	case KeyShift:
		camera_movement.y = -1;
		break;
	default:
		break;
	}
}

void game_mouse_moved(int dx, int dy)
{
	const double sensitivity = 0.002;

	cam.forward = vec3_add(cam.forward, vec3_scale(cam.right, dx * sensitivity));

	cam.right = vec3_add(cam.right, vec3_scale(cam.forward, -dx * sensitivity));

	cam.forward = vec3_add(cam.forward, vec3_scale(cam.up, -dy * sensitivity));

	cam.up = vec3_add(cam.up, vec3_scale(cam.forward, dy * sensitivity));

	cam.forward = vec3_normalize(cam.forward);
	cam.right = vec3_normalize(cam.right);
	cam.up = vec3_normalize(cam.up);
}

void game_mouse_pressed(void) { lockMouseOnNextFrame = true; }
