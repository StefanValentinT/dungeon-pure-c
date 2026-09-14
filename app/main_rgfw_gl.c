#define RGFW_IMPLEMENTATION
#define RGFW_OPENGL
#define GL_SILENCE_DEPRECATION

#include "../game.h"
#include "portaudio.h"
#include "rgfw.h"
#include <OpenGL/gl3.h>

#define NANOS_IN_SEC (1000 * 1000 * 1000)

static const char* vs = "#version 330 core\n"
                        "layout(location=0) in vec2 p;"
                        "layout(location=1) in vec2 uv;"
                        "out vec2 v;"
                        "void main(){gl_Position=vec4(p,0,1);v=uv;}";

static const char* fs = "#version 330 core\n"
                        "in vec2 v;"
                        "out vec4 c;"
                        "uniform sampler2D tex;"
                        "void main(){c=texture(tex,v);}";
u64 get_time(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return NANOS_IN_SEC * ts.tv_sec + ts.tv_nsec;
}

int rgfwKeyToKey(RGFW_key key)
{
	switch (key)
	{
	case RGFW_keyA:
		return KeyA;
	case RGFW_keyB:
		return KeyB;
	case RGFW_keyC:
		return KeyC;
	case RGFW_keyD:
		return KeyD;
	case RGFW_keyE:
		return KeyE;
	case RGFW_keyF:
		return KeyF;
	case RGFW_keyG:
		return KeyG;
	case RGFW_keyH:
		return KeyH;
	case RGFW_keyI:
		return KeyI;
	case RGFW_keyJ:
		return KeyJ;
	case RGFW_keyK:
		return KeyK;
	case RGFW_keyL:
		return KeyL;
	case RGFW_keyM:
		return KeyM;
	case RGFW_keyN:
		return KeyN;
	case RGFW_keyO:
		return KeyO;
	case RGFW_keyP:
		return KeyP;
	case RGFW_keyQ:
		return KeyQ;
	case RGFW_keyR:
		return KeyR;
	case RGFW_keyS:
		return KeyS;
	case RGFW_keyT:
		return KeyT;
	case RGFW_keyU:
		return KeyU;
	case RGFW_keyV:
		return KeyV;
	case RGFW_keyW:
		return KeyW;
	case RGFW_keyX:
		return KeyX;
	case RGFW_keyY:
		return KeyY;
	case RGFW_keyZ:
		return KeyZ;

	case RGFW_keySpace:
		return KeySpace;
	case RGFW_keyTab:
		return KeyTab;
	case RGFW_keyEnter:
		return KeyEnter;
	case RGFW_keyShiftL:
	case RGFW_keyShiftR:
		return KeyShift;
	case RGFW_keyEscape:
		return KeyEscape;

	default:
		return -1;
	}
}

int main(void)
{
	Game game = game_init();
	const bool limit_fps = game.limit_fps;
	
	PaError err = Pa_Initialize();
	if (err != paNoError)
	{
		fprintf(stderr, "Error: %s\n", Pa_GetErrorText(err));
		return EXIT_FAILURE;
	}

	PaStream* stream;

	err = Pa_OpenDefaultStream(
	    &stream, 0, game.audio_channels, paInt16, game.audio_sample_rate,
	    game.audio_sample_rate / game.fps, NULL, NULL
	);

	if (err != paNoError)
	{
		fprintf(stderr, "PortAudio-Error: %s\n", Pa_GetErrorText(err));
		Pa_Terminate();
		return EXIT_FAILURE;
	}

	// err = Pa_StartStream(stream);
	// if (err != paNoError)
	// {
	// 	fprintf(stderr, "PortAudio-Error: %s\n", Pa_GetErrorText(err));
	// 	Pa_CloseStream(stream);
	// 	Pa_Terminate();
	// 	return EXIT_FAILURE;
	// }

	RGFW_init("main", RGFW_initOpenGL);

	RGFW_glHints* hints = RGFW_getGlobalHints_OpenGL();
	hints->major = 3;
	hints->minor = 3;
	RGFW_setGlobalHints_OpenGL(hints);

	RGFW_window* win = RGFW_createWindow(
	    "SoftRender", 0, 0, game.display_width, game.display_height,
	    RGFW_windowOpenGL | RGFW_windowCenter
	);

	if (!win)
	{
		printf("Failed to initialize window.");
		return EXIT_FAILURE;
	}

	RGFW_window_makeCurrentContext_OpenGL(win);

	GLuint v = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(v, 1, &vs, 0);
	glCompileShader(v);

	GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(f, 1, &fs, 0);
	glCompileShader(f);

	GLuint program = glCreateProgram();
	glAttachShader(program, v);
	glAttachShader(program, f);
	glLinkProgram(program);
	glDeleteShader(v);
	glDeleteShader(f);

	float quad[] = {-1, -1, 0, 1, 1, -1, 1, 1, 1, 1, 1, 0, -1, -1, 0, 1, 1, 1, 1, 0, -1, 1, 0, 0};

	GLuint vao, vbo;
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);

	glUseProgram(program);
	glBindVertexArray(vao);

	glVertexAttribPointer(0, 2, GL_FLOAT, 0, 4 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, 0, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);

	GLuint tex;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(
	    GL_TEXTURE_2D, 0, GL_RGBA8, game.display_width, game.display_height, 0, GL_RGBA,
	    GL_UNSIGNED_BYTE, 0
	);
	
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	u64 delta_time = NANOS_IN_SEC / game.fps;
	printf("target delta time = %llu\n", delta_time);

	u64 start, end, delta = delta_time;

	int fb_w = 0;
	int fb_h = 0;
	int viewport_w = 0;
	int viewport_h = 0;
	int viewport_x = 0;
	int viewport_y = 0;
	
	int mousex, mousey;

	while (!RGFW_window_shouldClose(win))
	{
		start = get_time();

		*game.delta_mousex = 0.0;
		*game.delta_mousey = 0.0;

		RGFW_event event;
		while (RGFW_window_checkEvent(win, &event))
		{
			if (event.type == RGFW_windowClose)
			{
				break;
			}
			else if (event.type == RGFW_keyPressed)
			{
				int key = rgfwKeyToKey(event.key.value);
				if (key != -1)
				{
					game.key_map[key] = true;
				}
			} else if (event.type == RGFW_keyReleased)
			{
				int key = rgfwKeyToKey(event.key.value);
				if (key != -1)
				{
					game.key_map[key] = false;
				}
			} else if (event.type == RGFW_mouseButtonPressed)
			{
				game.key_map[MOUSE_BUTTON_LEFT] = true;
			} else if (event.type == RGFW_mouseButtonReleased)
			{
				game.key_map[MOUSE_BUTTON_LEFT] = false;
			} else if (*game.lock_mouse && event.type == RGFW_mouseRawMotion)
			{
				*game.delta_mousex = event.delta.x;
				*game.delta_mousey = event.delta.y;
			}
		}

		int new_fb_w, new_fb_h;
		RGFW_window_getSizeInPixels(win, &new_fb_w, &new_fb_h);
		if (new_fb_w != fb_w || new_fb_h != fb_h)
		{
		    fb_w = new_fb_w;
		    fb_h = new_fb_h;

		    viewport_w = fb_w;
		    viewport_h = fb_w * game.display_height / game.display_width;

		    if (viewport_h > fb_h)
		    {
		        viewport_h = fb_h;
		        viewport_w = fb_h * game.display_width / game.display_height;
		    }

		    viewport_x = (fb_w - viewport_w) >> 1;
		    viewport_y = (fb_h - viewport_h) >> 1;

		    glViewport(viewport_x, viewport_y, viewport_w, viewport_h);
		}

		if (!*game.lock_mouse)
		{
			RGFW_window_getMouse(win, &mousex, &mousey);
			double mx = mousex * ((double)fb_w / game.display_width);
			double my = mousey * ((double)fb_h / game.display_height);
			double x_relative = (mx - viewport_x) / (double)viewport_w;
			double y_relative = (my - viewport_y) / (double)viewport_h;
			if (y_relative < 0.0 || y_relative > 1.0 || x_relative < 0.0  || x_relative > 1.0) {
				*game.mousex_relative = -1.0;
				*game.mousey_relative = -1.0;
				*game.mouse_in_window = false;
			} else {
				*game.mousex_relative = x_relative;
				*game.mousey_relative = y_relative;
				*game.mouse_in_window = true;
			}
		}
		
		game_update((float)delta / NANOS_IN_SEC);

		if (*game.lock_mouse)
		{
			RGFW_window_showMouse(win, 0);
			RGFW_window_setRawMouseMode(win, RGFW_TRUE);
			RGFW_window_captureMouse(win, true);
		} else
		{
			RGFW_window_setRawMouseMode(win, RGFW_FALSE);
			RGFW_window_showMouse(win, 1);
			RGFW_window_captureMouse(win, false);
		}

		// PaError err = Pa_WriteStream(stream, game.audio, game.audioSampleRate / game.fps);
		// if (err != paNoError)
		// {
		// 	fprintf(stderr, "PortAudio-Error: %s\n", Pa_GetErrorText(err));
		// 	// break;
		// }

		glClear(GL_COLOR_BUFFER_BIT);
		glTexSubImage2D(
		    GL_TEXTURE_2D, 0, 0, 0, game.display_width, game.display_height, GL_BGRA,
		    GL_UNSIGNED_BYTE, game.display
		);
		glDrawArrays(GL_TRIANGLES, 0, 6);

		RGFW_window_swapBuffers_OpenGL(win);

		end = get_time();
		delta = end - start;
		if (limit_fps)
		{
			if (delta < delta_time)
			{
				usleep((delta_time - delta) / 1000);
				end = get_time();
				delta = end - start;
			}
		}
	}

	RGFW_window_close(win);

	return EXIT_SUCCESS;
}
