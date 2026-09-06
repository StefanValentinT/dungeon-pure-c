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

Key rgfwKeyToKey(RGFW_key key)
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
		fprintf(stderr, "Unsupported key %d\n", key);
		abort();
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
	bool locked = false;
	i32 lastMouseX = 0;
	i32 lastMouseY = 0;

	int fb_w = 0;
	int fb_h = 0;
	int viewport_w = 0;
	int viewport_h = 0;
	int viewport_x = 0;
	int viewport_y = 0;

	while (!RGFW_window_shouldClose(win))
	{
		start = get_time();

		RGFW_event event;
		while (RGFW_window_checkEvent(win, &event))
		{
			if (event.type == RGFW_windowClose)
			{
				break;
			}
			else if (event.type == RGFW_keyPressed)
			{
				Key key = rgfwKeyToKey(event.key.value);
				game.key_map[key] = true;
			}
			else if (event.type == RGFW_keyReleased)
			{
				Key key = rgfwKeyToKey(event.key.value);
				game.key_map[key] = false;
			}
			else if (event.type == RGFW_mouseButtonPressed)
			{
				game.key_map[MOUSE_BUTTON_LEFT] = true;
			}
			else if (event.type == RGFW_mouseButtonReleased)
			{
				game.key_map[MOUSE_BUTTON_LEFT] = false;
			}
			else if (locked && event.type == RGFW_mouseRawMotion)
			{
				game_mouse_moved(event.delta.x, event.delta.y);
			}
		}


		game_update((float)delta / NANOS_IN_SEC);

		if (*game.lock_mouse_on_next_frame)
		{
			if (!locked)
			{
				RGFW_window_getMouse(win, &lastMouseX, &lastMouseY);

				RGFW_window_showMouse(win, 0);
				RGFW_window_setRawMouseMode(win, RGFW_TRUE);
				locked = true;
			}
			RGFW_window_moveMouse(win, lastMouseX, lastMouseY);
		}
		else
		{
			if (locked)
			{
				RGFW_window_setRawMouseMode(win, RGFW_FALSE);
				RGFW_window_showMouse(win, 1);
				RGFW_window_moveMouse(win, lastMouseX, lastMouseY);

				locked = false;
			}
		}

		// PaError err = Pa_WriteStream(stream, game.audio, game.audioSampleRate / game.fps);
		// if (err != paNoError)
		// {
		// 	fprintf(stderr, "PortAudio-Error: %s\n", Pa_GetErrorText(err));
		// 	// break;
		// }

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
