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

	bool* lockMouseOnNextFrame;
	
	Color* display;
	u32 displayHeight;
	u32 displayWidth;

	int16_t* audio;
	u32 audioSampleRate;
	u32 audioChannels;
} Game;

typedef enum : u8 {
		KeyA = 'a',
		KeyB = 'b',
		KeyC = 'c',
		KeyD = 'd',
		KeyE = 'e',
		KeyF = 'f',
		KeyG = 'g',
		KeyH = 'h',
		KeyI = 'i',
		KeyJ = 'j',
		KeyK = 'k',
		KeyL = 'l',
		KeyM = 'm',
		KeyN = 'n',
		KeyO = 'o',
		KeyP = 'p',
		KeyQ = 'q',
		KeyR = 'r',
		KeyS = 's',
		KeyT = 't',
		KeyU = 'u',
		KeyV = 'v',
		KeyW = 'w',
		KeyX = 'x',
		KeyY = 'y',
		KeyZ = 'z',
		KeySpace = ' ',
		KeyEnter = '\n',
		KeyTab = '\t',

		KeyShift,
		KeyEsc,
} Key;

Game game_init(void);
void game_update(float dt);
void game_key_up(Key key);
void game_key_down(Key key);
void game_mouse_moved(i32 deltaX, i32 deltaY);
void game_mouse_pressed(void);

#endif
