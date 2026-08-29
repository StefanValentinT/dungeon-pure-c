#include "../game.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "display.c"
#include "font.c"

#define FPS 60

#define AUDIO_SAMPLE_RATE 44100
static_assert(AUDIO_SAMPLE_RATE % FPS == 0, "Audio sample rate must be divisible by fps.");
#define AUDIO_CHANNELS 2
#define AUDIO_FRAMES (AUDIO_SAMPLE_RATE / FPS)
#define AUDIO_CAPACITY (AUDIO_FRAMES * AUDIO_CHANNELS)

#define BACKGROUND COL(0x16, 0x1B, 0x36)

#define NEAR_PLANE 0.1

static i16 audio[AUDIO_CAPACITY];
static bool lockMouseOnNextFrame = false;

#define CAMERA_SPEED 100.0
#define CAMERA_SENSITIVITY 0.002

static struct
{
	vec3f pos;
} cam;

typedef struct
{
	unsigned short x0,y0,x1,y1;
	float xoff,yoff,xadvance;
} bakedchar;

#include "monogram.h"

vec3 camera_movement;

Game game_init()
{
	cam.pos = make_vec3f(0.0, 0.0, -1.0);
	camera_movement = make_vec3(0, 0, 0);

	clear_screen(BACKGROUND);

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

static size inline vec_to_pos(vec2 vec)
{
	return vec.y * DISPLAY_WIDTH + vec.x;
}

bool projection(vec3 v, vec2* out)
{
	const double x = (double)v.x - cam.pos.x;
	const double y = (double)v.y - cam.pos.y;
	const double z = (double)v.z - cam.pos.z;

	if (z <= NEAR_PLANE)
		return false;

	const double x_projected = x / z;
	const double y_projected = y / z;

	const double sx = x_projected * DISPLAY_WIDTH * 0.5 + DISPLAY_WIDTH * 0.5;

	const double sy = -y_projected * DISPLAY_HEIGHT * 0.5 + DISPLAY_HEIGHT * 0.5;

	if (sx < 0.0 || sx >= DISPLAY_WIDTH || sy < 0.0 || sy >= DISPLAY_HEIGHT)
		return false;

	*out = make_vec2((u32)sx, (u32)sy);

	return true;
}

void game_update(float dt)
{
	clear_screen(RED);

	const char* message = "Hello World!";
	int scale = 5;
	int n = strlen(message);
	float pen_x = 50.0;
	float pen_y = 100.0;

	for (int i = 0; i < n; i++){
		bakedchar cdata = monogram_char_data[message[i] - monogram_FIRST_CHAR];
		for (int dy = cdata.y0; dy < cdata.y1; dy++){
			for (int dx = cdata.x0; dx < cdata.x1; dx++){
				unsigned char grey = monogram_data[dy * monogram_WIDTH + dx];
				int x = pen_x + (dx  - cdata.x0 + cdata.xoff) * scale;
				int y = pen_y + (dy - cdata.y0 + cdata.yoff) * scale;

    			if (grey != 0) {
    				for (int sx = 0; sx < scale; sx++){
    					for (int sy = 0; sy <scale; sy++){
    						put_checked(x+sx, y+sy, COL(grey, grey, grey));
    					}
    				}
    				// pen_x += scale;
    				// pen_y += scale;
    			}
			}
		}
		pen_x += cdata.xadvance * scale;
	}
	
	return;

	const double speed = CAMERA_SPEED * dt;
	cam.pos.x += camera_movement.x * speed;
	cam.pos.z += camera_movement.z * speed;
	cam.pos.y += camera_movement.y * speed;

	camera_movement.x = 0;
	camera_movement.y = 0;
	camera_movement.z = 0;

	// audio_update();

	double fps = 1.0 / dt;
	draw_fps(fps);

	// printf("%s\n", msg);

	vec3 a = make_vec3(-100, -100, 300);
	vec3 b = make_vec3(-100, 100, 300);
	vec3 c = make_vec3(100, 100, 300);
	vec3 d = make_vec3(100, -100, 300);

	vec2 screenA, screenB, screenC, screenD;
	bool t1 = projection(a, &screenA);
	bool t2 = projection(b, &screenB);
	bool t3 = projection(c, &screenC);
	bool t4 = projection(d, &screenD);
	if (!t1 || !t2 || !t3 || !t4)
		return;

	draw_triangle(screenA, screenB, screenC, COL(0xEf, 0x33, 0x77));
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
