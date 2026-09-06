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
void renderer_push_cube(double x, double y, double z,
                        int width,
                        bool front, bool back, bool left, bool right, bool top, bool bottom);
size renderer_get_vertex_count();
size renderer_draw();

#endif
#if __INCLUDE_LEVEL__ == 0

#include "stdio.h"
#include "stdlib.h"
#include "math.h"

#include "resources.c"
#include "display.c"

#define NEAR_PLANE 1.0
#define FOV_RAD (90.0 * PI / 180.0)

struct
{
	Vertex* vertices;
	size vertex_count;
	size vertex_capacity;
	
	Texture* textures;
	size texture_count;
	size texture_capacity;
} renderer = {NULL, 0, 0, NULL, 0, 0};

size renderer_get_vertex_count()
{
	return renderer.vertex_count;
}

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
		yAxis.x = sin(angle_radians + PI);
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
    double f = 1.0 / tan(FOV_RAD / 2.0);

    v.x = (v.x / v.z) * f;
    v.y = (v.y / v.z) * f;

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

bool triangle_outside_frustum(vec3 a, vec3 b, vec3 c)
{
    double half_height_a = a.z * tan(FOV_RAD / 2.0);
    double half_height_b = b.z * tan(FOV_RAD / 2.0);
    double half_height_c = c.z * tan(FOV_RAD / 2.0);

    double half_width_a = half_height_a * DISPLAY_ASPECT;
    double half_width_b = half_height_b * DISPLAY_ASPECT;
    double half_width_c = half_height_c * DISPLAY_ASPECT;

    if (a.z < NEAR_PLANE &&
        b.z < NEAR_PLANE &&
        c.z < NEAR_PLANE)
        return true;

    if (a.z > FAR_PLANE &&
        b.z > FAR_PLANE &&
        c.z > FAR_PLANE)
        return true;

    if (a.x < -half_width_a &&
        b.x < -half_width_b &&
        c.x < -half_width_c)
        return true;

    if (a.x > half_width_a &&
        b.x > half_width_b &&
        c.x > half_width_c)
        return true;

    if (a.y > half_height_a &&
        b.y > half_height_b &&
        c.y > half_height_c)
        return true;

    if (a.y < -half_height_a &&
        b.y < -half_height_b &&
        c.y < -half_height_c)
        return true;

    return false;
}

void renderer_push_triangle(
    vec3 a, vec3 b, vec3 c,
    u8 au, u8 av,
    u8 bu, u8 bv,
    u8 cu, u8 cv, Texture tex
)
{
	if (a.z > FAR_PLANE && b.z > FAR_PLANE && c.z > FAR_PLANE)
	{
		return;
	}

	a = rotate(a, camera.pos, -camera.yaw, Y_AXIS);
	a = rotate(a, camera.pos, -camera.pitch, X_AXIS);
	a = vec3_sub(a, camera.pos);
		
	b = rotate(b, camera.pos, -camera.yaw, Y_AXIS);
	b = rotate(b, camera.pos, -camera.pitch, X_AXIS);
	b = vec3_sub(b, camera.pos);
	
	c = rotate(c, camera.pos, -camera.yaw, Y_AXIS);
	c = rotate(c, camera.pos, -camera.pitch, X_AXIS);
	c = vec3_sub(c, camera.pos);

	a.x *= DISPLAY_ASPECT;
	b.x *= DISPLAY_ASPECT;
	c.x *= DISPLAY_ASPECT;

	vec3 in[3] = {a, b, c};
	u8 iu[3] = {au, bu, cu}, iv[3] = {av, bv, cv};

	vec3 out[4];
	u8 ou[4], ov[4];
	int count = 0;

	for (int i = 0; i < 3; i++)
	{
		int j = (i + 1) % 3;
		bool a_in = in[i].z >= NEAR_PLANE;
		bool b_in = in[j].z >= NEAR_PLANE;

		if (a_in)
		{
			out[count] = in[i];
			ou[count] = iu[i];
			ov[count] = iv[i];
			count++;
		}

		if (a_in != b_in)
		{
			out[count] = clip_line(
				in[i], in[j],
				iu[i], iv[i], iu[j], iv[j],
				&ou[count], &ov[count], NEAR_PLANE
			);
			count++;
		}
	}

	for (int i = 1; i < count - 1; i++)
	{
		renderer_push_vertex(out[0], ou[0], ov[0]);
		renderer_push_vertex(out[i], ou[i], ov[i]);
		renderer_push_vertex(out[i + 1], ou[i + 1], ov[i + 1]);
		renderer_push_triangle_texture(tex);
	}
}

void renderer_push_cube(double x, double y, double z,
                        int width,
                        bool front, bool back, bool left, bool right, bool top, bool bottom)
{
	vec3 a  = make_vec3(x,         y,         z-width);
	vec3 b  = make_vec3(x,         y + width, z-width);
	vec3 c  = make_vec3(x - width, y + width, z-width);
	vec3 d  = make_vec3(x - width, y,         z-width);
	
	vec3 a2 = make_vec3(x,         y,         z);
	vec3 b2 = make_vec3(x,         y + width, z);
	vec3 c2 = make_vec3(x - width, y + width, z);
	vec3 d2 = make_vec3(x  -width, y,         z);

	// front
	if (front)
	{
	renderer_push_triangle(a, b, c, 16, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(a, c, d, 16, 16, 0, 0, 0, 16, GRASS_SIDE);
	}

	// right
	if (right)
	{
	renderer_push_triangle(a, a2, b2, 0, 16, 16, 16, 16, 0, GRASS_SIDE);
	renderer_push_triangle(a, b2, b, 0, 16, 16, 0, 0, 0, GRASS_SIDE);
	}

	// back
	if (back)
	{
	renderer_push_triangle(a2, c2, b2, 0, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(a2, d2, c2, 0, 16, 16, 16, 16, 0, GRASS_SIDE);
	}

	// left
	if (left)
	{
	renderer_push_triangle(d, c, c2, 16, 16, 16, 0, 0, 0, GRASS_SIDE);
	renderer_push_triangle(d, c2, d2, 16, 16, 0, 0, 0, 16, GRASS_SIDE);
	}

	// top
	if (top)
	{
	renderer_push_triangle(b, b2, c2, 16, 16, 16, 0, 0, 0, GRASS_TOP);
	renderer_push_triangle(b, c2, c, 16, 16, 0, 0, 0, 16, GRASS_TOP);
	}

	// bottom
	if (bottom)
	{
	renderer_push_triangle(a, d2, a2, 16, 16, 0, 0, 16, 0, GRASS_BOTTOM);
	renderer_push_triangle(a, d, d2, 16, 16, 0, 16, 0, 0, GRASS_BOTTOM);
	}
}

size renderer_draw()
{
	size draw_count = 0;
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

		// Backface culling
		double cross =
		    (screenB.x - screenA.x) * (screenC.y - screenA.y) -
		    (screenB.y - screenA.y) * (screenC.x - screenA.x);
		if (cross >= 0)
		{
		    continue;
		}
		
		draw_triangle(screenA, screenB, screenC,
		              az, bz, cz,
		              a.u, a.v, b.u, b.v, c.u, c.v, tex);
		draw_count += 3;
	}
	return draw_count;
}

#endif
