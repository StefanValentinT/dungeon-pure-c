#ifndef VECTOR_H
#define VECTOR_H

typedef struct
{
	u32 x, y;
} vec2;

typedef struct
{
	i32 x, y, z;
} vec3;

typedef struct
{
	double x, y, z;
} vec3f;

vec2 make_vec2(u32 x, u32 y);
vec3 make_vec3(i32 x, i32 y, i32 z);
vec3f make_vec3f(double x, double y, double z);

void print_vec3f(vec3f vec);
void print_vec2(vec2 vec);

#endif
#if __INCLUDE_LEVEL__ == 0

#include <math.h>
#include <stdio.h>

vec2 make_vec2(u32 x, u32 y)
{
	return (vec2){.x = x, .y = y};
}

vec3 make_vec3(i32 x, i32 y, i32 z)
{
	return (vec3){.x = x, .y = y, .z = z};
}
vec3f make_vec3f(double x, double y, double z)
{
	return (vec3f){.x = x, .y = y, .z = z};
}

void print_vec3f(vec3f vec)
{
	printf("Vec3 {x: %f, y: %f, z. %f}", vec.x, vec.y, vec.z);
}
void print_vec2(vec2 vec)
{
	printf("Vec2 {x: %d, y: %d}", vec.x, vec.y);
}

static double vec3_dot(vec3f a, vec3f b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static vec3f vec3_cross(vec3f a, vec3f b)
{
	return make_vec3f(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static vec3f vec3_add(vec3f a, vec3f b)
{
	return make_vec3f(a.x + b.x, a.y + b.y, a.z + b.z);
}
static vec3f vec3_sub(vec3f a, vec3f b)
{
	return make_vec3f(a.x - b.x, a.y - b.y, a.z - b.z);
}

static vec3f vec3_scale(vec3f v, double s)
{
	return make_vec3f(v.x * s, v.y * s, v.z * s);
}
static double vec3_length(vec3f v)
{
	return sqrt(vec3_dot(v, v));
}

static vec3f vec3_normalize(vec3f v)
{
	double length = sqrt(vec3_dot(v, v));

	return vec3_scale(v, 1.0 / length);
}
#endif
