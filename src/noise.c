#ifndef NOISE_H
#define NOISE_H

// OpenSimplex2S ported to C - originally made by Kurt Spencer and released into public domain
// "to make cool things" - I hope this qualifies as such.

void set_seed(u64 seed);
void set_time_seed();
float noise2d(double x, double y);

#endif
#if __INCLUDE_LEVEL__ == 0

#include <math.h>
#include <stdio.h>
#include <time.h>

static u64 seed;
void set_seed(u64 new_seed)
{
	seed = new_seed;
}
void set_time_seed()
{
	seed = (u64)time(NULL);
}

#define SKEW_2D 0.366025403784439
#define UNSKEW_2D -0.21132486540518713

#define PRIME_X 0x5205402B9270C86FL
#define PRIME_Y 0x598CD327003817B5L
#define PRIME_Z 0x5BCC226E9FA0BACBL
#define HASH_MULTIPLIER 0x53A3F72DEEC546F5L

#define N_GRADS_2D_EXPONENT 7
#define N_GRADS_2D (1 << N_GRADS_2D_EXPONENT)
#define NORMALIZER_2D 0.05481866495625118

#define RSQUARED_2D (2.0f / 3.0)

float GRADIENTS_2D[N_GRADS_2D * 2] =
{
	6.980896, 16.853374, 16.853374, 6.980896, 16.853374, -6.980896, 6.980896,
	-16.853374, -6.980896, -16.853374, -16.853374, -6.980896, -16.853374, 6.980896,
	-6.980896, 16.853374, 2.381054, 18.085899, 11.105002, 14.472322, 14.472322,
	11.105002, 18.085899, 2.381054, 18.085899, -2.381054, 14.472322, -11.105002,
	11.105002, -14.472322, 2.381054, -18.085899, -2.381054, -18.085899, -11.105002,
	-14.472322, -14.472322, -11.105002, -18.085899, -2.381054, -18.085899, 2.381054,
	-14.472322, 11.105002, -11.105002, 14.472322, -2.381054, 18.085899, 6.980896,
	16.853374, 16.853374, 6.980896, 16.853374, -6.980896, 6.980896, -16.853374,
	-6.980896, -16.853374, -16.853374, -6.980896, -16.853374, 6.980896, -6.980896,
	16.853374, 2.381054, 18.085899, 11.105002, 14.472322, 14.472322, 11.105002,
	18.085899, 2.381054, 18.085899, -2.381054, 14.472322, -11.105002, 11.105002,
	-14.472322, 2.381054, -18.085899, -2.381054, -18.085899, -11.105002, -14.472322,
	-14.472322, -11.105002, -18.085899, -2.381054, -18.085899, 2.381054, -14.472322,
	11.105002, -11.105002, 14.472322, -2.381054, 18.085899, 6.980896, 16.853374,
	16.853374, 6.980896, 16.853374, -6.980896, 6.980896, -16.853374, -6.980896,
	-16.853374, -16.853374, -6.980896, -16.853374, 6.980896, -6.980896, 16.853374,
	2.381054, 18.085899, 11.105002, 14.472322, 14.472322, 11.105002, 18.085899,
	2.381054, 18.085899, -2.381054, 14.472322, -11.105002, 11.105002, -14.472322,
	2.381054, -18.085899, -2.381054, -18.085899, -11.105002, -14.472322, -14.472322,
	-11.105002, -18.085899, -2.381054, -18.085899, 2.381054, -14.472322, 11.105002,
	-11.105002, 14.472322, -2.381054, 18.085899, 6.980896, 16.853374, 16.853374,
	6.980896, 16.853374, -6.980896, 6.980896, -16.853374, -6.980896, -16.853374,
	-16.853374, -6.980896, -16.853374, 6.980896, -6.980896, 16.853374, 2.381054,
	18.085899, 11.105002, 14.472322, 14.472322, 11.105002, 18.085899, 2.381054,
	18.085899, -2.381054, 14.472322, -11.105002, 11.105002, -14.472322, 2.381054,
	-18.085899, -2.381054, -18.085899, -11.105002, -14.472322, -14.472322,
	-11.105002, -18.085899, -2.381054, -18.085899, 2.381054, -14.472322, 11.105002,
	-11.105002, 14.472322, -2.381054, 18.085899, 6.980896, 16.853374, 16.853374,
	6.980896, 16.853374, -6.980896, 6.980896, -16.853374, -6.980896, -16.853374,
	-16.853374, -6.980896, -16.853374, 6.980896, -6.980896, 16.853374, 2.381054,
	18.085899, 11.105002, 14.472322, 14.472322, 11.105002, 18.085899, 2.381054,
	18.085899, -2.381054, 14.472322, -11.105002, 11.105002, -14.472322, 2.381054,
	-18.085899, -2.381054, -18.085899, -11.105002, -14.472322, -14.472322,
	-11.105002, -18.085899, -2.381054, -18.085899, 2.381054, -14.472322, 11.105002,
	-11.105002, 14.472322, -2.381054, 18.085899, 6.980896, 16.853374, 16.853374,
	6.980896, 16.853374, -6.980896, 6.980896, -16.853374, -6.980896, -16.853374,
	-16.853374, -6.980896, -16.853374, 6.980896, -6.980896, 16.853374
};

static float grad(long xsvp, long ysvp, float dx, float dy) {
    long hash = seed ^ xsvp ^ ysvp;
    hash *= HASH_MULTIPLIER;
    hash ^= hash >> (64 - N_GRADS_2D_EXPONENT + 1);
    int gi = (int)hash & ((N_GRADS_2D - 1) << 1);
    return GRADIENTS_2D[gi | 0] * dx + GRADIENTS_2D[gi | 1] * dy;
}
    
float noise2d_unskewed_base(double xs, double ys)
{
	int xsb = floor(xs), ysb = floor(ys);
	float xi = (float)(xs - xsb), yi = (float)(ys - ysb);
 	u64 xsbp = xsb * PRIME_X, ysbp = ysb * PRIME_Y;
 	
	float t = (xi + yi) * (float)UNSKEW_2D;
    float dx0 = xi + t, dy0 = yi + t;

    // First vertex.
    float a0 = RSQUARED_2D - dx0 * dx0 - dy0 * dy0;
    float value = (a0 * a0) * (a0 * a0) * grad(xsbp, ysbp, dx0, dy0);

    // Second vertex.
    float a1 = (float)(2 * (1 + 2 * UNSKEW_2D) * (1 / UNSKEW_2D + 2)) * t +
		((float)(-2 * (1 + 2 * UNSKEW_2D) * (1 + 2 * UNSKEW_2D)) + a0);
    float dx1 = dx0 - (float)(1 + 2 * UNSKEW_2D);
    float dy1 = dy0 - (float)(1 + 2 * UNSKEW_2D);
    value += (a1 * a1) * (a1 * a1) * grad(xsbp + PRIME_X, ysbp + PRIME_Y, dx1, dy1);

    // Third and fourth vertices.
	float xmyi = xi - yi;
	if (t < UNSKEW_2D)
	{
		if (xi + xmyi > 1)
		{
			float dx2 = dx0 - (float)(3 * UNSKEW_2D + 2);
			float dy2 = dy0 - (float)(3 * UNSKEW_2D + 1);
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value +=
				    (a2 * a2) * (a2 * a2) * grad(xsbp + (PRIME_X << 1), ysbp + PRIME_Y, dx2, dy2);
			}
		}
		else
		{
			float dx2 = dx0 - (float)UNSKEW_2D;
			float dy2 = dy0 - (float)(UNSKEW_2D + 1);
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value += (a2 * a2) * (a2 * a2) * grad(xsbp, ysbp + PRIME_Y, dx2, dy2);
			}
		}

		if (yi - xmyi > 1)
		{
			float dx3 = dx0 - (float)(3 * UNSKEW_2D + 1);
			float dy3 = dy0 - (float)(3 * UNSKEW_2D + 2);
			float a3 = RSQUARED_2D - dx3 * dx3 - dy3 * dy3;
			if (a3 > 0)
			{
				value +=
				    (a3 * a3) * (a3 * a3) * grad(xsbp + PRIME_X, ysbp + (PRIME_Y << 1), dx3, dy3);
			}
		}
		else
		{
			float dx3 = dx0 - (float)(UNSKEW_2D + 1);
			float dy3 = dy0 - (float)UNSKEW_2D;
			float a3 = RSQUARED_2D - dx3 * dx3 - dy3 * dy3;
			if (a3 > 0)
			{
				value += (a3 * a3) * (a3 * a3) * grad(xsbp + PRIME_X, ysbp, dx3, dy3);
			}
		}
	}
	else
	{
		if (xi + xmyi < 0)
		{
			float dx2 = dx0 + (float)(1 + UNSKEW_2D);
			float dy2 = dy0 + (float)UNSKEW_2D;
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value += (a2 * a2) * (a2 * a2) * grad(xsbp - PRIME_X, ysbp, dx2, dy2);
			}
		}
		else
		{
			float dx2 = dx0 - (float)(UNSKEW_2D + 1);
			float dy2 = dy0 - (float)UNSKEW_2D;
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value += (a2 * a2) * (a2 * a2) * grad(xsbp + PRIME_X, ysbp, dx2, dy2);
			}
		}

		if (yi < xmyi)
		{
			float dx2 = dx0 + (float)UNSKEW_2D;
			float dy2 = dy0 + (float)(UNSKEW_2D + 1);
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value += (a2 * a2) * (a2 * a2) * grad(xsbp, ysbp - PRIME_Y, dx2, dy2);
			}
		}
		else
		{
			float dx2 = dx0 - (float)UNSKEW_2D;
			float dy2 = dy0 - (float)(UNSKEW_2D + 1);
			float a2 = RSQUARED_2D - dx2 * dx2 - dy2 * dy2;
			if (a2 > 0)
			{
				value += (a2 * a2) * (a2 * a2) * grad(xsbp, ysbp + PRIME_Y, dx2, dy2);
			}
		}
	}
	return value;
}

float noise2d(double x, double y)
{
	double s = SKEW_2D * (x + y);
	double xs = x + s, ys = y + s;
	return noise2d_unskewed_base(xs, ys);
}

#endif
