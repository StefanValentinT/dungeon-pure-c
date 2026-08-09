#ifndef RESOURCES_H
#define RESOURCES_H

#include "rl/raylib.h"
#include <stdint.h>

#define TEXTURE_SIZE 16
#define TEXTURE_SIZE_SQUARED TEXTURE_SIZE* TEXTURE_SIZE
#define ATLAS_WIDTH 16
#define ATLAS_HEIGHT 48
#define ATLAS_SIZE (ATLAS_WIDTH * ATLAS_HEIGHT)

Texture2D load_texture(void);

void flip_texture_vertical(
    const unsigned char* src, unsigned char* dst, int width, int hieght
);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "../res/data/grass_bottom.h"
#include "../res/data/grass_side.h"
#include "../res/data/grass_top.h"
#include "rl/raylib.h"

// clang-format off
const unsigned char TEST_TEX_DATA[ATLAS_SIZE * 4] = {
	TEX_DATA_GRASS_TOP
	TEX_DATA_GRASS_SIDE
	TEX_DATA_GRASS_BOTTOM

};
// clang-format on

inline void flip_texture_vertical(
    const unsigned char* src, unsigned char* dst, int width, int height
)
{
	for (int y = 0; y < height; y++)
	{
		int dst_y = height - 1 - y;

		for (int x = 0; x < width; x++)
		{
			int src_idx = (y * width + x) * 4;
			int dst_idx = (dst_y * width + x) * 4;

			dst[dst_idx + 0] = src[src_idx + 0]; // R
			dst[dst_idx + 1] = src[src_idx + 1]; // G
			dst[dst_idx + 2] = src[src_idx + 2]; // B
			dst[dst_idx + 3] = src[src_idx + 3]; // A
		}
	}
}

Texture2D load_texture(void)
{
	unsigned char flipped_data[ATLAS_SIZE * 4];
	flip_texture_vertical(
	    TEST_TEX_DATA, flipped_data, ATLAS_WIDTH, ATLAS_HEIGHT
	);

	Image img = {
	    .data = flipped_data,
	    .width = ATLAS_WIDTH,
	    .height = ATLAS_HEIGHT,
	    .mipmaps = 1,
	    .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
	};

	return LoadTextureFromImage(img);
}

#endif
