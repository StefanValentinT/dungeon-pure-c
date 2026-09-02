#include "../game.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display.c"
#include "resources.c"
#include "vectors.c"

#define FPS 400

#define AUDIO_SAMPLE_RATE 44000
static_assert(AUDIO_SAMPLE_RATE % FPS == 0, "Audio sample rate must be divisible by fps.");
#define AUDIO_CHANNELS 2
#define AUDIO_FRAMES (AUDIO_SAMPLE_RATE / FPS)
#define AUDIO_CAPACITY (AUDIO_FRAMES * AUDIO_CHANNELS)

#define BACKGROUND COL(0x16, 0x1B, 0x36)

#define NEAR_PLANE 0.1

static i16 audio[AUDIO_CAPACITY];
static bool lockMouseOnNextFrame = false;

#define CAMERA_SPEED 200.0
#define CAMERA_SENSITIVITY 0.002

static struct
{
	vec3 pos;
} cam;

vec3 camera_movement;

Game game_init()
{
	cam.pos = make_vec3(0.0, 0.0, -1.0);
	camera_movement = make_vec3(0, 0, 0);

	clear_screen(BACKGROUND);

	for (size i = 0; i < AUDIO_CAPACITY; i++)
	{
		audio[i] = 1000;
	}

	set_font(IOSEVKA);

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

size vec_to_pos(vec2 vec)
{
	return vec.y * DISPLAY_WIDTH + vec.x;
}

typedef enum
{
	X_AXIS,
	Y_AXIS,
	Z_AXIS
} Axis;

#define ORIGIN (vec3){.x = 0, .y = 0, .z = 0}

vec3 rotate(vec3 pos, vec3 around, double angle, Axis axis)
{
	double radians = (angle / 180.0) * M_PI;

	vec3 xAxis = make_vec3(1, 0, 0);
	vec3 yAxis = make_vec3(0, 1, 0);
	vec3 zAxis = make_vec3(0, 0, 1);

	pos.x -= around.x;
	pos.y -= around.y;
	pos.z -= around.z;

	if (axis == Z_AXIS)
	{
		xAxis.x = cos(radians);
		xAxis.y = sin(radians);
		yAxis.x = sin(radians + M_PI);
		yAxis.y = cos(radians);
	} else if (axis == Y_AXIS)
	{
		xAxis.x = cos(radians);
		xAxis.z = -sin(radians);
		zAxis.x = sin(radians);
		zAxis.z = cos(radians);
	} else if (axis == X_AXIS)
	{
		yAxis.y = cos(radians);
		yAxis.z = -sin(radians);
		zAxis.y = sin(radians);
		zAxis.z = cos(radians);
	}

	vec3 old = pos;
	pos.x = old.x * xAxis.x + old.y * yAxis.x + old.z * zAxis.x;
	pos.y = old.x * xAxis.y + old.y * yAxis.y + old.z * zAxis.y;
	pos.z = old.x * xAxis.z + old.y * yAxis.z + old.z * zAxis.z;

	pos.x += around.x;
	pos.y += around.y;
	pos.z += around.z;

	return pos;
}

bool projection(vec3 v, vec2* out, double* out_z)
{
	const double x = (double)v.x - cam.pos.x;
	const double y = (double)v.y - cam.pos.y;
	const double z = (double)v.z - cam.pos.z;

	if (z <= NEAR_PLANE)
		return false;

	const double x_projected = x / z;
	const double y_projected = y / z;

	const double sx = x_projected * DISPLAY_HEIGHT * 0.5 + DISPLAY_WIDTH * 0.5;
	const double sy = -y_projected * DISPLAY_HEIGHT * 0.5 + DISPLAY_HEIGHT * 0.5;

	if (sx < 0.0 || sx >= DISPLAY_WIDTH || sy < 0.0 || sy >= DISPLAY_HEIGHT)
		return false;

	*out = make_vec2((u32)sx, (u32)sy);
	*out_z = z;

	return true;
}

void draw()
{
	vec3 a = rotate(make_vec3(100, -100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 b = rotate(make_vec3(100,  100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 c = rotate(make_vec3(-100, 100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 d = rotate(make_vec3(-100, -100, 300), ORIGIN, 30.0f, Y_AXIS);

	vec2 screenA, screenB, screenC, screenD;
	double zA, zB, zC, zD;
	bool t1 = projection(a, &screenA, &zA);
	bool t2 = projection(b, &screenB, &zB);
	bool t3 = projection(c, &screenC, &zC);
	bool t4 = projection(d, &screenD, &zD);
	if (!t1 || !t2 || !t3 || !t4)
		return;

	draw_triangle(screenA, screenB, screenC, zA, zB, zC, COL(0xEf, 0x33, 0x77), false);
	draw_triangle(screenC, screenD, screenA, zC, zD, zA, COL(0xEf, 0x33, 0x77), true);
	draw_point(screenA, RED);
	draw_point(screenB, GREEN);
	draw_point(screenC, BLUE);
}

int angle = 0;

void game_update(float dt)
{
	clear_screen(BACKGROUND);

	angle++;

	const double speed = CAMERA_SPEED * dt;
	cam.pos.x += camera_movement.x * speed;
	cam.pos.z += camera_movement.z * speed;
	cam.pos.y += camera_movement.y * speed;

	camera_movement.x = 0;
	camera_movement.y = 0;
	camera_movement.z = 0;

	// audio_update();

	draw();
	double fps = 1.0 / dt;
	draw_fps(fps);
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
}

void game_mouse_pressed(void)
{
	lockMouseOnNextFrame = true;
}
