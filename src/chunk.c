#ifndef CHUNK_H
#define CHUNK_H

#define BLOCK_SIZE 200

#define CHUNK_SIZE 32

typedef struct
{
	u64 x, y, z;
	
	bool present[CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE];
} Chunk;

void chunk_init(Chunk* chunk, u64 x, u64 z);
void chunk_draw(Chunk* chunk);
int chunk_height(Chunk* c, int x, int z);
bool chunk_get(Chunk* c, int x, int y, int z);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "noise.c"
#include "renderer.c"

static inline u32 chunk_index(u32 x, u32 y, u32 z)
{
	return (x * CHUNK_SIZE * CHUNK_SIZE)
         + (y * CHUNK_SIZE)
         + z;
}

void chunk_init(Chunk* chunk, u64 x, u64 z)
{
	chunk->x = x;
	chunk->z = z;
	for (int dx = 0; dx < CHUNK_SIZE; dx++)
	{
		for (int dz = 0; dz < CHUNK_SIZE; dz++)
		{
			float n = noise2d((x + dx)/10.0, (z + dz)/10.0);
			int height = (n + 2.0)*3.0;
			for (int y = 0; y < height; y++){
				chunk->present[chunk_index(dx, y, dz)] = true;
			}
		}
	}
}

bool chunk_get(Chunk* chunk, int x, int y, int z)
{
	if ( x < 0 || x > CHUNK_SIZE - 1
	  || y < 0 || y > CHUNK_SIZE - 1
	  || x < 0 || x > CHUNK_SIZE - 1)
	{
		return false;
	}
	return chunk->present[chunk_index(x, y, z)];
}

int chunk_height(Chunk* chunk, int x, int z)
{
	int h = 0;
	for (int gy = 0; gy < CHUNK_SIZE; gy++)
	{
		if (!chunk->present[chunk_index(x, gy, z)])
			break;
		h++;
	}
	return h;
}

void chunk_draw(Chunk* chunk)
{
	int rsize = BLOCK_SIZE * CHUNK_SIZE;
	int basex = rsize * chunk->x,
		basey = rsize * chunk->y,
		basez = rsize * chunk->z;
	for (int x = 0; x < CHUNK_SIZE; x++)
	{
		for (int y = 0; y < CHUNK_SIZE; y++)
		{
			for (int z = 0; z < CHUNK_SIZE; z++){
				if (chunk->present[chunk_index(x, y, z)]){
					bool front = true, back = true, left = true, right = true, top = true, bottom = true;
				
					if (x+1 < CHUNK_SIZE && chunk->present[chunk_index(x+1, y,   z  )]) right  = false;
					if (x-1 >= 0          && chunk->present[chunk_index(x-1, y,   z  )]) left   = false;
					if (y+1 < CHUNK_SIZE && chunk->present[chunk_index(x,   y+1, z  )]) top    = false;
					if (y-1 >= 0          && chunk->present[chunk_index(x,   y-1, z  )]) bottom = false;
					if (z+1 < CHUNK_SIZE && chunk->present[chunk_index(x,   y,   z+1)]) back   = false;
					if (z-1 >= 0          && chunk->present[chunk_index(x,   y,   z-1)]) front  = false;
				
					renderer_push_cube(basex + x * BLOCK_SIZE, basey + y * BLOCK_SIZE, basez + z * BLOCK_SIZE, BLOCK_SIZE,
					                   front, back, left,  right, top, bottom);
				}
			}
		}
	}
}


#endif
