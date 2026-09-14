#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "src/prelude.h"

#define COL(R, G, B) (Color){.r = (R), .g = (G), .b = (B)}

typedef struct {
	u8 b, g, r;
	u8 a;
} Color;

typedef struct
{
	u32 fps;
	bool limit_fps;

	
	Color* display;
	u32 display_height;
	u32 display_width;

	bool* key_map;
	
	bool* lock_mouse;
	double* delta_mousex;
	double* delta_mousey;
	
	bool* mouse_in_window;
	double* mousex_relative;
	double* mousey_relative;

	int16_t* audio;
	u32 audio_sample_rate;
	u32 audio_channels;
} Game;

#define KEY_COUNT (MOUSE_BUTTON_LEFT + 1)
typedef enum
{
		KeyA,
		KeyB,
		KeyC,
		KeyD,
		KeyE,
		KeyF,
		KeyG,
		KeyH,
		KeyI,
		KeyJ,
		KeyK,
		KeyL,
		KeyM,
		KeyN,
		KeyO,
		KeyP,
		KeyQ,
		KeyR,
		KeyS,
		KeyT,
		KeyU,
		KeyV,
		KeyW,
		KeyX,
		KeyY,
		KeyZ,

		KeySpace,
		KeyEnter,
		KeyTab,
		KeyShift,
		KeyEscape,

		MOUSE_BUTTON_LEFT
} Key;

Game game_init(void);
void game_update(float dt);

#endif
