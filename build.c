#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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

void mysystem(char* cmd)
{
	printf("[RUN] %s\n", cmd);
	system(cmd);
}

#define CMD_SIZE 2048

int main(void)
{
	char command[CMD_SIZE];
	system("mkdir -p out");
	char* cflags = "-Wall -Wextra -std=c23 -pedantic -g";

	// Game logic

	char* gameSources[256];
	int cmd_len = 0;
	DIR* src;
	struct dirent* ent;
	cmd_len += snprintf(command, sizeof(command), "gcc -shared -o out/libgame.so -Isrc %s", cflags);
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

	FileInfo infoSource = fileInfo(appSource);
	if (!infoSource.exists)
	{
		fprintf(stderr, "Application does not exist in '%s'.", appSource);
		return EXIT_FAILURE;
	}
	FileInfo infoBinary = fileInfo(appBinary);
	if (!infoBinary.exists || infoSource.lastModified > infoBinary.lastModified)
	{
		snprintf(
		    command, sizeof(command),
		    "gcc -o %s %s -O3 %s -Lout -Llib -lportaudio -framework CoreAudio "
		    "-framework AudioUnit -framework AudioToolbox "
		    "-lgame %s",
		    appBinary, appSource, appBuildOptions, cflags
		);
		mysystem(command);
	}

	return EXIT_SUCCESS;
}
