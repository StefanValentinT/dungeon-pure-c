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

#define NEAR_PLANE 10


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

typedef struct {
	vec3 pos;
	u8 u, v;
} Vertex;

struct {
	Vertex* vertices;
	size vertex_count;
	size capacity;
} renderer = {NULL, 0, 0};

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

void projection(vec3 v, vec2* out, double* out_z)
{
    v.x = v.x / v.z;
    v.y = v.y / v.z;

    v.x = (v.x + 1.0) * 0.5 * DISPLAY_WIDTH;
    v.y = (1.0 - v.y) * 0.5 * DISPLAY_HEIGHT;

    *out = make_vec2((i32)v.x, (i32)v.y);
    *out_z = v.z;
}

void renderer_flush(){
	renderer.vertex_count = 0;
}

void renderer_push_vertex(vec3 vec, u8 u, u8 v){
	if (renderer.capacity < renderer.vertex_count + 1)
	{
		u32 new_cap = (renderer.capacity == 0) ? 128 : renderer.capacity * 2;
		void* temp = realloc(renderer.vertices, new_cap * sizeof(Vertex));
		if (temp == NULL){
			fprintf(stderr, "Failed to allocate memory for renderer.\n Aborting.\n");
			exit(EXIT_FAILURE);
		}
		renderer.vertices = (Vertex*) temp;
		renderer.capacity = new_cap;
	}
	renderer.vertices[renderer.vertex_count] = (Vertex){vec, u, v};
	renderer.vertex_count++;
}

vec3 clip_line(vec3 a, vec3 b, u8 au, u8 av, u8 bu, u8 bv, u8* outu, u8* outv, double z_plane){
	double t = (z_plane - a.z) / (b.z - a.z);
	
	vec3 point;
	point.x = a.x + (b.x - a.x) * t;
	point.y = a.y + (b.y - a.y) * t;
	point.z = z_plane;

	*outu = (u8)(au + (bu - au) * t);
	*outv = (u8)(av + (bv - av) * t);

	return point;	
}


void renderer_push_triangle(
    vec3 a, vec3 b, vec3 c,
    u8 au, u8 av,
    u8 bu, u8 bv,
    u8 cu, u8 cv
){
	a = vec3_sub(a, cam.pos);
	b = vec3_sub(b, cam.pos);
	c = vec3_sub(c, cam.pos);
	a.x *= DISPLAY_ASPECT;
	b.x *= DISPLAY_ASPECT;
	c.x *= DISPLAY_ASPECT;
	
	vec3 clipped[3] = {0};
	u8 clipped_u[3] = {0}, clipped_v[3] = {0};
	vec3 not_clipped[3] = {0};
	u8 not_clipped_u[3] = {0}, not_clipped_v[3] = {0};
	int clipped_count = 0;
	int unclipped_count = 0;

	if (a.z < NEAR_PLANE) {
		clipped[clipped_count] = a;
		clipped_u[clipped_count] = au;
		clipped_v[clipped_count] = av;
		clipped_count++;
	} else {
		not_clipped[unclipped_count] = a;
		not_clipped_u[unclipped_count] = au;
		not_clipped_v[unclipped_count] = av;
		unclipped_count++;
	}
	if (b.z < NEAR_PLANE) {
		clipped[clipped_count] = b;
		clipped_u[clipped_count] = bu;
		clipped_v[clipped_count] = bv;
		clipped_count++;
	} else {
		not_clipped[unclipped_count] = b;
		not_clipped_u[unclipped_count] = bu;
		not_clipped_v[unclipped_count] = bv;
		unclipped_count++;
	}
	if (c.z < NEAR_PLANE) {
		clipped[clipped_count] = c;
		clipped_u[clipped_count] = cu;
		clipped_v[clipped_count] = cv;
		clipped_count++;
	} else {
		not_clipped[unclipped_count] = c;
		not_clipped_u[unclipped_count] = cu;
		not_clipped_v[unclipped_count] = cv;
		unclipped_count++;
	}

	vec3 p1, p2;
	u8 p1u, p1v, p2u, p2v;
	switch (clipped_count)
	{
	case 0:
		renderer_push_vertex(a, au, av);
		renderer_push_vertex(b, bu, bv);
		renderer_push_vertex(c, cu, cv);
		break;

	case 1:
		p1 = clip_line(clipped[0], not_clipped[0],
		               clipped_u[0], clipped_v[0],
		               not_clipped_u[0], not_clipped_v[0],
		               &p1u, &p1v, NEAR_PLANE);		
		p2 = clip_line(clipped[0], not_clipped[1],
		               clipped_u[0], clipped_v[0],
		               not_clipped_u[1], not_clipped_v[1],
		               &p2u, &p2v, NEAR_PLANE);

		renderer_push_vertex(not_clipped[0], not_clipped_u[0], not_clipped_v[0]);
		renderer_push_vertex(p1, p1u, p1v);
		renderer_push_vertex(p2, p2u, p2v);
		
		renderer_push_vertex(not_clipped[0], not_clipped_u[0], not_clipped_v[0]);
		renderer_push_vertex(not_clipped[1], not_clipped_u[1], not_clipped_v[1]);
		renderer_push_vertex(p2, p2u, p2v);
		break;
		
	case 2:
		p1 = clip_line(clipped[0], not_clipped[0],		
		               clipped_u[0], clipped_v[0],
		               not_clipped_u[0], not_clipped_v[0],
		               &p1u, &p1v, NEAR_PLANE);		
		p2 = clip_line(clipped[1], not_clipped[0],
		               clipped_u[1], clipped_v[1],
		               not_clipped_u[0], not_clipped_v[0],
		               &p2u, &p2v, NEAR_PLANE);		

		renderer_push_vertex(p1, p1u, p1v);
		renderer_push_vertex(p2, p2u, p2v);
		renderer_push_vertex(not_clipped[0], not_clipped_u[0], not_clipped_v[0]);
	}
}

void renderer_render(){
	for (size i = 0; (i + 2) < renderer.vertex_count; i += 3){
		Vertex a = renderer.vertices[i];
		Vertex b = renderer.vertices[i+1];
		Vertex c = renderer.vertices[i+2];

		vec2 screenA, screenB, screenC;
		double az, bz, cz;
		projection(a.pos, &screenA, &az);
		projection(b.pos, &screenB, &bz);
		projection(c.pos, &screenC, &cz);

		draw_triangle(screenA, screenB, screenC,
		              az, bz, cz,
		              a.u, a.v, b.u, b.v, c.u, c.v);
	}
}

void draw()
{
	renderer_flush();

	vec3 a = rotate(make_vec3( 100, -100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 b = rotate(make_vec3( 100,  100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 c = rotate(make_vec3(-100,  100, 300), ORIGIN, 30.0f, Y_AXIS);
	vec3 d = rotate(make_vec3(-100, -100, 300), ORIGIN, 30.0f, Y_AXIS);
	
	vec3 a2 = rotate(make_vec3( 100, -100, 500), ORIGIN, 30.0f, Y_AXIS);
	vec3 b2 = rotate(make_vec3( 100,  100, 500), ORIGIN, 30.0f, Y_AXIS);
	vec3 c2 = rotate(make_vec3(-100,  100, 500), ORIGIN, 30.0f, Y_AXIS);
	vec3 d2 = rotate(make_vec3(-100, -100, 500), ORIGIN, 30.0f, Y_AXIS);

	// front
	renderer_push_triangle(a, b, c, 16, 16, 16, 0, 0, 0);
	renderer_push_triangle(a, c, d, 16, 16, 0, 0, 0, 16);

	// right
	renderer_push_triangle(a, a2, b2, 16, 16, 16, 0, 0, 0);
	renderer_push_triangle(a, b2, b, 16, 16, 0, 0, 0, 16);

	// back
	renderer_push_triangle(a2, c2, b2, 16, 16, 0, 0, 16, 0);
	renderer_push_triangle(a2, d2, c2, 16, 16, 0, 16, 0, 0);

	// left
	renderer_push_triangle(d, c, c2, 16, 16, 0, 0, 0, 0);
	renderer_push_triangle(d, c2, d2, 16, 16, 0, 0, 16, 16);

	// top
	renderer_push_triangle(b, b2, c2, 16, 16, 16, 0, 0, 0);
	renderer_push_triangle(b, c2, c, 16, 16, 0, 0, 0, 16);

	// bottom
	renderer_push_triangle(a, d2, a2, 16, 16, 0, 0, 16, 0);
	renderer_push_triangle(a, d, d2, 16, 16, 0, 16, 0, 0);

	renderer_render();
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
	// lockMouseOnNextFrame = true;
}
