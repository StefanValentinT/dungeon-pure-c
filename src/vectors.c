#ifndef VECTOR_H
#define VECTOR_H

typedef struct
{
	double x, y, z;
} vec3;

vec3 make_vec3(double x, double y, double z);
vec3 vec3_sub(vec3 a, vec3 b);
void print_vec3(vec3 vec);

#endif
#if __INCLUDE_LEVEL__ == 0

// #include <math.h>
#include <stdio.h>

vec3 make_vec3(double x, double y, double z)
{
	return (vec3){.x = x, .y = y, .z = z};
}

void print_vec3(vec3 vec)
{
	printf("Vec3 {x: %f, y: %f, z. %f}", vec.x, vec.y, vec.z);
}

vec3 vec3_sub(vec3 a, vec3 b)
{
	return make_vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

/*
static double vec3_dot(vec3 a, vec3 b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static vec3 vec3_cross(vec3 a, vec3 b)
{
	return make_vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static vec3 vec3_add(vec3 a, vec3 b)
{
	return make_vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static vec3 vec3_scale(vec3 v, double s)
{
	return make_vec3(v.x * s, v.y * s, v.z * s);
}
static double vec3_length(vec3 v)
{
	return sqrt(vec3_dot(v, v));
}

static vec3 vec3_normalize(vec3 v)
{
	double length = sqrt(vec3_dot(v, v));

	return vec3_scale(v, 1.0 / length);
}
*/

#endif
