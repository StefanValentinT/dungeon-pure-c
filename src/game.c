#include "../game.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display.c"
#include "resources.c"
#include "renderer.c"
#include "vectors.c"

#define FPS 100

#define AUDIO_SAMPLE_RATE 44000
static_assert(AUDIO_SAMPLE_RATE % FPS == 0, "Audio sample rate must be divisible by fps.");
#define AUDIO_CHANNELS 2
#define AUDIO_FRAMES (AUDIO_SAMPLE_RATE / FPS)
#define AUDIO_CAPACITY (AUDIO_FRAMES * AUDIO_CHANNELS)

static bool key_map[KEY_COUNT];

static i16 audio[AUDIO_CAPACITY];
static bool lock_mouse = false;

#define CAMERA_SPEED 200.0
#define CAMERA_SENSITIVITY 0.001

vec3 camera_movement;

Game game_init()
{
	camera_init();
	camera_movement = make_vec3(0, 0, 0);

	clear_screen(BACKGROUND);

	for (size i = 0; i < AUDIO_CAPACITY; i++)
	{
		audio[i] = 1000;
	}

	set_font(IOSEVKA);

	return (Game){
	    .fps = FPS,

	    .lock_mouse_on_next_frame = &lock_mouse,

	    .display = display,
	    .display_height = DISPLAY_HEIGHT,
	    .display_width = DISPLAY_WIDTH,

	    .key_map = key_map,

	    .audio = audio,
	    .audio_sample_rate = AUDIO_SAMPLE_RATE,
	    .audio_channels = AUDIO_CHANNELS,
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

double splash_time = 5.0;

void draw()
{
	renderer_flush();

	vec3 a = make_vec3( 100, -100, 300);
	vec3 b = make_vec3( 100,  100, 300);
	vec3 c = make_vec3(-100,  100, 300);
	vec3 d = make_vec3(-100, -100, 300);
	
	vec3 a2 = make_vec3( 100, -100, 500);
	vec3 b2 = make_vec3( 100,  100, 500);
	vec3 c2 = make_vec3(-100,  100, 500);
	vec3 d2 = make_vec3(-100, -100, 500);

	// front
	renderer_push_triangle(a, b, c, 16, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(a, c, d, 16, 16, 0, 0, 0, 16, GRASS_SIDE);

	// right
	renderer_push_triangle(a, a2, b2, 0, 16, 16, 16, 16, 0, GRASS_SIDE);
	renderer_push_triangle(a, b2, b, 0, 16, 16, 0, 0, 0, GRASS_SIDE);

	// back
	renderer_push_triangle(a2, c2, b2, 0, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(a2, d2, c2, 0, 16, 16, 16, 16, 0, GRASS_SIDE);

	// left
	renderer_push_triangle(d, c, c2, 16, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(d, c2, d2, 16, 16, 0, 0, 0, 16, GRASS_SIDE);

	// top
	renderer_push_triangle(b, b2, c2, 16, 16, 16, 0, 0, 0, GRASS_TOP);
	renderer_push_triangle(b, c2, c, 16, 16, 0, 0, 0, 16, GRASS_TOP);

	// bottom
	renderer_push_triangle(a, d2, a2, 16, 16, 0, 0, 16, 0, GRASS_BOTTOM);
	renderer_push_triangle(a, d, d2, 16, 16, 0, 16, 0, 0, GRASS_BOTTOM);

	renderer_draw();

	vec2 center = make_vec2(DISPLAY_WIDTH/2, DISPLAY_HEIGHT/2);
	draw_line(make_vec2(center.x - 10, center.y), make_vec2(center.x + 10, center.y), WHITE);
	draw_line(make_vec2(center.x, center.y - 10), make_vec2(center.x, center.y + 10), WHITE);
}

void update_keys()
{
	if (key_map[KeyEscape])
	{
		lock_mouse = false;
	}
	if (key_map[MOUSE_BUTTON_LEFT])
	{
		lock_mouse = true;
	}
	if (key_map[KeyW])
	{
		camera_movement.z = 1;
	}
	if (key_map[KeyS])
	{
		camera_movement.z = -1;
	}
	if (key_map[KeyD])
	{
		camera_movement.x = 1;
	}
	if (key_map[KeyA])
	{
		camera_movement.x = -1;
	}
	if (key_map[KeySpace])
	{
		camera_movement.y = 1;
	}
	if (key_map[KeyShift])
	{
		camera_movement.y = -1;
	}
}

void draw_scene(float dt)
{
	clear_screen(BACKGROUND);
	update_keys();

	const double speed = CAMERA_SPEED * dt;
	camera_move(camera_movement.x, camera_movement.y, camera_movement.z, speed);
	camera_movement.x = 0;
	camera_movement.y = 0;
	camera_movement.z = 0;
	
	// audio_update();
	draw();
	
	double fps = 1.0 / dt;
	draw_fps(fps);
}

void game_update(float dt)
{
	if (splash_time > 0)
	{
		printf("%f\n", splash_time);
		draw_image(SPLASH2_IMAGE);
		splash_time -= dt;
	} else
	{
		draw_scene(dt);
	}
}

#define MAX_PITCH (M_PI / 2.0)

void game_mouse_moved(int dx, int dy)
{
	double yaw = camera_get_yaw();
	double pitch = camera_get_pitch();
	yaw -= dx * CAMERA_SENSITIVITY;
	pitch -= dy * CAMERA_SENSITIVITY;

	if (pitch > MAX_PITCH)
	{
		pitch = MAX_PITCH;
	} else if (pitch < -MAX_PITCH)
	{
		pitch = -MAX_PITCH;
	}

	camera_set_yaw(yaw);
	camera_set_pitch(pitch);
	camera_recalculate();
}

