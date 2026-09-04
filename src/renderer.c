#ifndef RENDERER_H
#define RENDERER_H

#include "vectors.c"
#include "resources.c"

typedef struct
{
	vec3 pos;
	u8 u, v;
} Vertex;

void camera_init();
void camera_set_pitch(double pitch);
double camera_get_pitch();
void camera_set_yaw(double yaw);
double camera_get_yaw();
void camera_recalculate();
void camera_move(double x, double y, double z, double speed);

void renderer_flush();
void renderer_push_triangle(
    vec3 a, vec3 b, vec3 c,
    u8 au, u8 av,
    u8 bu, u8 bv,
    u8 cu, u8 cv, Texture tex
);
void renderer_draw();

#endif
#if __INCLUDE_LEVEL__ == 0

#include "stdio.h"
#include "stdlib.h"
#include "math.h"

#include "resources.c"
#include "display.c"

#define NEAR_PLANE 1.0

struct
{
	Vertex* vertices;
	size vertex_count;
	size vertex_capacity;
	
	Texture* textures;
	size texture_count;
	size texture_capacity;
} renderer = {NULL, 0, 0, NULL, 0, 0};

static struct
{
	vec3 pos;
	double yaw;
	double pitch;

	vec3 forward;
	vec3 right;
} camera;

void camera_init()
{
	camera.pos = make_vec3(0.0, 0.0, -100.0);
	camera.yaw = 0.0;
	camera.pitch = 0.0;
	camera_recalculate();
}

void camera_set_pitch(double pitch)
{
	camera.pitch = pitch;
}
double camera_get_pitch()
{
	return camera.pitch;
}
void camera_set_yaw(double yaw)
{
	camera.yaw = yaw;
}
double camera_get_yaw()
{
	return camera.yaw;
}

void camera_recalculate()
{
	camera.forward = make_vec3(
	    sin(camera.yaw),
	    0,
	    cos(camera.yaw)
	);
	camera.right = make_vec3(
	    cos(camera.yaw),
	    0,
	    -sin(camera.yaw)
	);
}

void camera_move(double x, double y, double z, double speed)
{
	camera.pos.x += camera.forward.x * z * speed;
	camera.pos.z += camera.forward.z * z * speed;
	camera.pos.x += camera.right.x * x * speed;
	camera.pos.z += camera.right.z * x * speed;
	camera.pos.y += y * speed;
}

typedef enum
{
	X_AXIS,
	Y_AXIS,
	Z_AXIS
} Axis;

#define ORIGIN (vec3){.x = 0, .y = 0, .z = 0}

vec3 rotate(vec3 pos, vec3 around, double angle_radians, Axis axis)
{
	vec3 xAxis = make_vec3(1, 0, 0);
	vec3 yAxis = make_vec3(0, 1, 0);
	vec3 zAxis = make_vec3(0, 0, 1);

	pos.x -= around.x;
	pos.y -= around.y;
	pos.z -= around.z;

	if (axis == Z_AXIS)
	{
		xAxis.x = cos(angle_radians);
		xAxis.y = sin(angle_radians);
		yAxis.x = sin(angle_radians + M_PI);
		yAxis.y = cos(angle_radians);
	} else if (axis == Y_AXIS)
	{
		xAxis.x = cos(angle_radians);
		xAxis.z = -sin(angle_radians);
		zAxis.x = sin(angle_radians);
		zAxis.z = cos(angle_radians);
	} else if (axis == X_AXIS)
	{
		yAxis.y = cos(angle_radians);
		yAxis.z = -sin(angle_radians);
		zAxis.y = sin(angle_radians);
		zAxis.z = cos(angle_radians);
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

    v.x = (v.x + 1.0) * (DISPLAY_WIDTH / 2);
    v.y = (1.0 - v.y) * (DISPLAY_HEIGHT / 2);

    *out = make_vec2((i32)v.x, (i32)v.y);
    *out_z = v.z;
}

void renderer_flush()
{
	renderer.vertex_count = 0;
	renderer.texture_count = 0;
}

void renderer_push_vertex(vec3 vec, u8 u, u8 v)
{
	if (renderer.vertex_capacity < renderer.vertex_count + 1)
	{
		u32 new_cap = (renderer.vertex_capacity == 0) ? 128 : renderer.vertex_capacity * 2;
		void* temp = realloc(renderer.vertices, new_cap * sizeof(Vertex));
		if (temp == NULL){
			fprintf(stderr, "Failed to allocate memory for renderer.\n Aborting.\n");
			exit(EXIT_FAILURE);
		}
		renderer.vertices = (Vertex*) temp;
		renderer.vertex_capacity = new_cap;
	}
	renderer.vertices[renderer.vertex_count] = (Vertex){vec, u, v};
	renderer.vertex_count++;
}

void renderer_push_triangle_texture(Texture tex)
{
	if (renderer.texture_capacity < renderer.texture_count + 1)
	{
		u32 new_cap = (renderer.texture_capacity == 0) ? 64 : renderer.texture_capacity * 2;
		void* temp = realloc(renderer.textures, new_cap * sizeof(Texture));
		if (temp == NULL){
			exit(EXIT_FAILURE);
		}
		renderer.textures = (Texture*) temp;
		renderer.texture_capacity = new_cap;
	}
	renderer.textures[renderer.texture_count++] = tex;
}

vec3 clip_line(vec3 a, vec3 b, u8 au, u8 av, u8 bu, u8 bv, u8* outu, u8* outv, double z_plane)
{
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
    u8 cu, u8 cv, Texture tex
)
{
	a = rotate(a, camera.pos, -camera.yaw, Y_AXIS);
	a = rotate(a, camera.pos, -camera.pitch, X_AXIS);
	
	b = rotate(b, camera.pos, -camera.yaw, Y_AXIS);
	b = rotate(b, camera.pos, -camera.pitch, X_AXIS);
	
	c = rotate(c, camera.pos, -camera.yaw, Y_AXIS);
	c = rotate(c, camera.pos, -camera.pitch, X_AXIS);
	
	a = vec3_sub(a, camera.pos);
	b = vec3_sub(b, camera.pos);
	c = vec3_sub(c, camera.pos);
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
		renderer_push_triangle_texture(tex);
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
		renderer_push_triangle_texture(tex);
		
		renderer_push_vertex(not_clipped[0], not_clipped_u[0], not_clipped_v[0]);
		renderer_push_vertex(not_clipped[1], not_clipped_u[1], not_clipped_v[1]);
		renderer_push_vertex(p2, p2u, p2v);
		renderer_push_triangle_texture(tex);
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
		renderer_push_triangle_texture(tex);
		break;
	}
}

void renderer_draw()
{
	for (size i = 0; (i + 2) < renderer.vertex_count; i += 3){
		Vertex a = renderer.vertices[i];
		Vertex b = renderer.vertices[i+1];
		Vertex c = renderer.vertices[i+2];
		Texture tex = renderer.textures[i/3];

		vec2 screenA, screenB, screenC;
		double az, bz, cz;
		projection(a.pos, &screenA, &az);
		projection(b.pos, &screenB, &bz);
		projection(c.pos, &screenC, &cz);

		draw_triangle(screenA, screenB, screenC,
		              az, bz, cz,
		              a.u, a.v, b.u, b.v, c.u, c.v, tex);
	}
}

#endif
