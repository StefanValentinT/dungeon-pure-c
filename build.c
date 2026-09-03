#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define RGFW_GL_RENDERER
// #define X11_RENDERER

#if defined(RGFW_GL_RENDERER)
#define RENDERER "rgfw_gl"
#elif defined(X11_RENDERER)
#define RENDERER "x11"
#else
#error "No Renderer selected."
#endif

typedef struct
{
	bool exists;
	time_t lastModified;
} FileInfo;

FileInfo fileInfo(char* path)
{
	struct stat st;
	if (stat(path, &st) != 0)
	{
		return (FileInfo){false, 0};
	}
	return (FileInfo){true, st.st_mtime};
}

void mysystem(const char* cmd)
{
	printf("[RUN] %s\n", cmd);

	clock_t start = clock();
	int exit_code = system(cmd);
	clock_t end = clock();

	double seconds = (double)(end - start) / CLOCKS_PER_SEC;
	if (exit_code == 0)
	{
		printf("[DONE] Finished in %.6f seconds.\n\n", seconds);
	}
	else
	{
		printf("[SIG %d] Exited erroneously in %.6f seconds.\n\n", exit_code, seconds);
	}
}

bool needs_rebuild(char* input_name, char* output_name)
{
	FileInfo inputInfo = fileInfo(input_name);
	FileInfo outputInfo = fileInfo(output_name);
	if (!inputInfo.exists)
	{
		fprintf(stderr, "Source file does not exist in '%s'.", input_name);
		exit(EXIT_FAILURE);
	}
	if (!outputInfo.exists || outputInfo.lastModified < inputInfo.lastModified)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void rebuild(char* exe_name)
{
	char cmd[256];

	if (needs_rebuild(__FILE__, exe_name))
	{
		snprintf(cmd, sizeof(cmd), "gcc -o %s %s", exe_name, __FILE__);
		system(cmd);
		printf("Succesfully rebuilt the build script.\n");
		printf("Running the new build script artifact.\n");
		system(exe_name);
		exit(EXIT_SUCCESS);
	}
	else
	{
		printf("Build script artifact is now up to date.\n");
	}
	printf("\n");
}

void build_tools()
{
	mysystem("gcc -o out/ttf2native build-src/ttf2native.c");
	mysystem("./out/ttf2native res/fonts/monogram.ttf out/assets/font_monogram.h MONOGRAM -s 12");
	mysystem("./out/ttf2native res/fonts/iosevka.ttf out/assets/font_iosevka.h IOSEVKA -s 32");

	mysystem("gcc -o out/png2native build-src/png2native.c");
	mysystem(
	    "./out/png2native res/textures/grass_side.png out/assets/texture_grass_side.h GRASS_SIDE"
	);
}

#define CMD_SIZE 2048

int main(int argc, char** argv)
{
	if (argc != 1)
	{
		fprintf(stderr, "'%s' takes no arguments but received %d.", argv[0], argc);
		abort();
	}
	rebuild(argv[0]);

	system("mkdir -p out");
	system("rm -rf out/assets");
	system("mkdir out/assets");

	build_tools();

	char command[CMD_SIZE];
	char* cflags = "-Wall -Wextra -std=c23 -pedantic -g";
	char* all_optim = "-O3 -flto";

	// Game logic

	char* gameSources[256];
	int cmd_len = 0;
	DIR* src;
	struct dirent* ent;
	cmd_len += snprintf(
	    command, sizeof(command),
	    "clang -shared -o out/libgame.so %s -include src/prelude.h -Isrc -Iout/assets %s",
	    all_optim,
	    cflags
	);
	if ((src = opendir("src")) != NULL)
	{
		while ((ent = readdir(src)) != NULL)
		{
			char* name = ent->d_name;
			size_t size = strlen(name);
			if (size > 2 && name[size - 2] == '.' && name[size - 1] == 'c')
			{
				cmd_len += snprintf(command + cmd_len, sizeof(command), " src/%s", name);
				if (cmd_len > CMD_SIZE)
				{
					fprintf(stderr, "Size reserved for command not enough. Can not build.");
					return EXIT_FAILURE;
				}
			}
		}
	}
	else
	{
		fprintf(stderr, "Can't open 'src'.");
		return EXIT_FAILURE;
	}
	mysystem(command);

	// Renderer

	char* appSource = "app/main_" RENDERER ".c";
	char* appBinary = "out/app";
	char* appBuildOptions = NULL;

#if defined(__APPLE__)

#if defined(RGFW_GL_RENDERER)
	appBuildOptions = "-Ilib -framework OpenGL -framework Cocoa";
#elif defined(X11_RENDERER)
	appBuildOptions = "-I/opt/X11/include -L/opt/X11/lib -lX11";
#else
	printf("Invalid renderer configuration.\n");
	abort();
#endif

#else
	// TODO: Test on linux.
	appBuildOptions = "-Ilib -lgl";
#endif

	if (needs_rebuild(appSource, appBinary))
	{
		snprintf(
		    command, sizeof(command),
		    "clang -o %s %s -O3 %s -Lout -Llib -lportaudio -framework CoreAudio "
		    "-framework AudioUnit -framework AudioToolbox "
		    "-lgame %s",
		    appBinary, appSource, appBuildOptions, cflags
		);
		mysystem(command);
	}

	return EXIT_SUCCESS;
}
