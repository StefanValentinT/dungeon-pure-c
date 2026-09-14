#include "../game.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display.c"
#include "resources.c"
#include "renderer.c"
#include "vectors.c"
#include "chunk.c"
#include "noise.c"

#define FPS 100
#define LIMIT_FPS false

#define AUDIO_SAMPLE_RATE 44000
static_assert(AUDIO_SAMPLE_RATE % FPS == 0, "Audio sample rate must be divisible by fps.");
#define AUDIO_CHANNELS 2
#define AUDIO_FRAMES (AUDIO_SAMPLE_RATE / FPS)
#define AUDIO_CAPACITY (AUDIO_FRAMES * AUDIO_CHANNELS)

static bool key_map[KEY_COUNT];
static bool last_key_map[KEY_COUNT];

static i16 audio[AUDIO_CAPACITY];

#define CAMERA_SPEED 400.0
#define CAMERA_SENSITIVITY 0.001

bool mouse_in_window = true;
bool lock_mouse = false;

double mousex_relative, mousey_relative;
double delta_mousex, delta_mousey;

Chunk chunk;

enum Scene
{
	SPLASH,
	MENU,
	GAME
};

struct {
	enum Scene scene;
	union {
		struct {double time; } splash;
	} as;
} scene;

#define SPEED 2.0
#define PLAYER_HEIGHT 2

typedef struct
{
	enum {PLAYER, CREATIVE} mode;
	vec3 pos;
	vec3 velocity;
	bool on_ground;
} Player;

Player player;

Game game_init()
{
	set_time_seed();
	
	camera_init();
	player = (Player) {PLAYER, make_vec3(0.0, 32.0, 0.0), make_vec3(0.0, 0.0, 0.0), false};
	
	chunk_init(&chunk, 0, 0);

	clear_screen(WHITE);

	for (size i = 0; i < AUDIO_CAPACITY; i++)
	{
		audio[i] = 1000;
	}

	set_font(IOSEVKA);

	scene.scene = GAME;
	// scene.as.splash.time = 2.0;

	return (Game){
	    .fps = FPS,
	    .limit_fps = LIMIT_FPS,

	    .display = display,
	    .display_height = DISPLAY_HEIGHT,
	    .display_width = DISPLAY_WIDTH,

	    .key_map = key_map,
	    
	    .lock_mouse = &lock_mouse,
	    .delta_mousex = &delta_mousex,
	    .delta_mousey = &delta_mousey,
	    .mouse_in_window = &mouse_in_window,
	    .mousex_relative = &mousex_relative,
	    .mousey_relative = &mousey_relative,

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

		phase += 2.0 * PI * frequency / sampleRate;

		if (phase >= 2.0 * PI)
			phase -= 2.0 * PI;
	}
}

void draw_world()
{
	renderer_flush();

	chunk_draw(&chunk);	
	
	size draw_count = renderer_draw();

	vec2 center = make_vec2(DISPLAY_WIDTH/2, DISPLAY_HEIGHT/2);
	draw_line(make_vec2(center.x - 10, center.y), make_vec2(center.x + 10, center.y), WHITE);
	draw_line(make_vec2(center.x, center.y - 10), make_vec2(center.x, center.y + 10), WHITE);

	char vmsg[50];
	snprintf(vmsg, sizeof(vmsg), "Vertex count  : %ld", renderer_get_vertex_count());
	draw_text(make_vec2(10, 50), vmsg, sizeof(vmsg), RED, 1);
	snprintf(vmsg, sizeof(vmsg), "Vertices drawn: %ld", draw_count);
	draw_text(make_vec2(10, 82), vmsg, sizeof(vmsg), RED, 1);
	snprintf(vmsg, sizeof(vmsg), "Game Mode: %s", player.mode == PLAYER ? "Player" : "Creative");
	draw_text(make_vec2(10, 112), vmsg, sizeof(vmsg), RED, 1);
}

void update_keys()
{
	if (key_map[KeyQ])
	{
		exit(0);
	}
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
		player.velocity.z = +1.0;
	}
	if (key_map[KeyS])
	{
		player.velocity.z = -1.0;
	}
	if (key_map[KeyD])
	{
		player.velocity.x = +1.0;
	}
	if (key_map[KeyA])
	{
		player.velocity.x = -1.0;
	}
	if (key_map[KeySpace])
	{
		if (player.mode == CREATIVE)
		{
			player.velocity.y = +1.0;
		}
		else if (player.on_ground)
		{
			player.velocity.y = +3.5;
		}
	}
	if (key_map[KeyShift])
	{
		if (player.mode == CREATIVE)
		{
			player.velocity.y = -1.0;
		}
	}
	if (key_map[KeyR] && !last_key_map[KeyR])
	{
		if (player.mode == PLAYER) player.mode = CREATIVE;
		else if (player.mode == CREATIVE) player.mode = PLAYER;
	}

	for (int i = 0; i < KEY_COUNT; i++)
	{
		last_key_map[i] = key_map[i];
	}
}

double player_velocy(double y, float dt)
{
	return y - (9.81 * dt);	
}

void player_update(float dt)
{
	double delta_x = camera.forward.x * player.velocity.z * SPEED * dt;
	double delta_z = camera.forward.z * player.velocity.z * SPEED * dt;

	delta_x += camera.right.x * player.velocity.x * SPEED * dt;
	delta_z += camera.right.z * player.velocity.x * SPEED * dt;

	bool do_move = true;
	for (int dy = 0; dy < PLAYER_HEIGHT; dy++)
	{
		int cx = (int)ceil(player.pos.x + delta_x);
		int cz = (int)ceil(player.pos.z + delta_z);
		if (chunk_get(&chunk, cx, floor(player.pos.y) + dy, cz))
		{
			do_move = false;
		}
	}
	if (do_move)
	{
		player.pos.x += delta_x;
		player.pos.z += delta_z;
	}

	player.pos.y += player.velocity.y * SPEED * dt;

	if (player.mode == PLAYER)
	{
		player.velocity.x = 0;
		player.velocity.z = 0;

		int bx = (int)ceil(player.pos.x);
		int bz = (int)ceil(player.pos.z);

		if (bx >= 0 && bx < CHUNK_SIZE &&
		    bz >= 0 && bz < CHUNK_SIZE)
		{
			int height = chunk_height(&chunk, bx, bz);
			if (player.pos.y > height)
			{
				player.velocity.y = player_velocy(player.velocity.y, dt);
				player.on_ground = false;
			}
			else
			{
				player.velocity.y = 0;
				player.pos.y = height;
				player.on_ground = true;
			}
		} else
		{
			player.velocity.y = player_velocy(player.velocity.y, dt);
			player.on_ground = false;
		}
	} else
	{
		player.velocity.x = 0;
		player.velocity.z = 0;
		player.velocity.y = 0;
	}

	camera.pos.x = player.pos.x * BLOCK_SIZE;
	camera.pos.y = (player.pos.y + PLAYER_HEIGHT) * BLOCK_SIZE;
	camera.pos.z = player.pos.z * BLOCK_SIZE;
}

char out_buffer[256];

void draw_scene(float dt)
{
	update_keys();

	// audio_update();
	draw_world();

	draw_text(make_vec2(10, DISPLAY_HEIGHT - 50), out_buffer, sizeof(out_buffer), RED, 1);
	
	double fps = 1.0 / dt;
	draw_fps(fps);
}

#define MAX_PITCH (PI / 2.0)

void camera_update(int dx, int dy)
{
	camera.yaw -= dx * CAMERA_SENSITIVITY;
	camera.pitch -= dy * CAMERA_SENSITIVITY;

	if (camera.pitch > MAX_PITCH)
	{
		camera.pitch = MAX_PITCH;
	} else if (camera.pitch < -MAX_PITCH)
	{
		camera.pitch = -MAX_PITCH;
	}

	camera_recalculate();
}

void game_update(float dt)
{
	switch (scene.scene)
	{
		case SPLASH:
			clear_screen(WHITE);
			draw_image(SPLASH2_IMAGE);
			scene.as.splash.time -= dt;
			if (scene.as.splash.time < 0)
			{
				scene.scene = MENU;
			}
			break;
		case MENU:
			clear_screen(WHITE);
			set_font(MONOGRAM);
			const char* text = "The Game";
			size text_len = 8;
			u8 scale = 5;
			vec2 text_size = measure_text(text, text_len, scale);
			vec2 pos = {
			    .x = (DISPLAY_WIDTH - text_size.x) / 2,
			    .y = 20
			};
			draw_text(pos, text, text_len, BLACK, scale);
			break;
		case GAME:
			clear_screen(SKY);
			camera_update(delta_mousex, delta_mousey);
			player_update(dt);
			draw_scene(dt);
			break;
	}
}
