#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define RGFW_GL_RENDERER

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

void rebuild(int argc, char** argv)
{
	char* exe_name = argv[0];
	char cmd[256];

	if (needs_rebuild(__FILE__, exe_name))
	{
		snprintf(cmd, sizeof(cmd), "gcc -o %s %s", exe_name, __FILE__);
		system(cmd);
		printf("Succesfully rebuilt the build script.\n");
		
		int cmd_len = 0;
		cmd_len += snprintf(cmd, sizeof(cmd), "%s ", exe_name);
		for (int i = 1; i < argc; i++)
		{
			cmd_len += snprintf(cmd + cmd_len, sizeof(cmd), "%s ", argv[i]);
		}
		printf("Running the new build script artifact.\n");
		system(cmd);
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
	mysystem("./out/png2native res/textures/grass_side.png out/assets/texture_grass_side.h GRASS_SIDE");
	mysystem("./out/png2native res/textures/grass_top.png out/assets/texture_grass_top.h GRASS_TOP");
	mysystem("./out/png2native res/textures/grass_bottom.png out/assets/texture_grass_bottom.h GRASS_BOTTOM");
	mysystem("./out/png2native res/splash2.png out/assets/image_splash2.h IMAGE_SPLASH2");
}

#define CMD_SIZE 4096

int add_dir_to_cmd(char* cmd, int cmd_len, char* dir_name)
{
	DIR* src;
	struct dirent* ent;
	if ((src = opendir(dir_name)) != NULL)
	{
		while ((ent = readdir(src)) != NULL)
		{
			char* name = ent->d_name;
			size_t size = strlen(name);
			if (size > 2 && name[size - 2] == '.' && name[size - 1] == 'c')
			{
				cmd_len += snprintf(cmd + cmd_len, CMD_SIZE, " src/%s", name);
				if (cmd_len > CMD_SIZE)
				{
					fprintf(stderr, "Size reserved for command not enough. Can not build.");
					exit(EXIT_FAILURE);
				}
			}
		}
	}
	else
	{
		fprintf(stderr, "Can't open 'src'.");
		exit(EXIT_FAILURE);
	}
	return cmd_len;
}

int main(int argc, char** argv)
{
	rebuild(argc, argv);
	
	bool release = false;
	if (argc == 2 && (strcmp(argv[1], "--release") == 0)){
		release = true;
		printf("Making a release build.\n");
	}
	if (argc > 2 || (argc > 1 && !release))
	{
		fprintf(stderr, "'%s' takes as its only argument optionally the '--release' flag.\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	system("mkdir -p out");
	system("rm -rf out/assets");
	system("mkdir out/assets");

	build_tools();

	char command[CMD_SIZE];
	int cmd_len;
	char* cflags = "-Wall -Wextra -std=c23 -pedantic";
	char* all_optim;
	if (release)
	{
	    all_optim = "-O3 "
	    "-ffast-math " // Sometimes leads to weird issues
	    "-flto=full "
	    "-march=native "
	    "-ffunction-sections "
	    "-fdata-sections "
	    "-fvisibility=hidden "
	    "-fno-semantic-interposition "
	    "-fstrict-aliasing "
	    "-fomit-frame-pointer "
	    "-fmerge-all-constants "
	    "-fvectorize "
	    "-fslp-vectorize "
	    "-fno-unwind-tables "
	    "-fno-asynchronous-unwind-tables "
	    "-fno-stack-protector "
	    "-DNDEBUG "
	    "-Wl,-dead_strip "
	    "-Wl,-x";
	} else
	{
		all_optim = "-O3 "
		"-ffast-math ";
	}

	// Game logic

	cmd_len = 0;

	cmd_len += snprintf(
	    command, sizeof(command),
	    "clang -shared -o out/libgame.so -include src/prelude.h -Isrc -Iout/assets %s %s",
	    all_optim,
	    cflags
	);
	cmd_len = add_dir_to_cmd(command, cmd_len, "src");
	mysystem(command);

	// Renderer

	cmd_len = 0;

	char* appSource = "app/main_" RENDERER ".c";
	char* appBinary;
	if (release)
	{
		appBinary = "out/app-release";
	} else
	{
		appBinary = "out/app";
	}
	char* appBuildOptions = NULL;

#if defined(__APPLE__)

#if defined(RGFW_GL_RENDERER)
	appBuildOptions = "-Iapp/app-lib -Lapp/app-lib -lportaudio "
		"-framework OpenGL -framework Cocoa -framework CoreAudio -framework AudioUnit -framework AudioToolbox";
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
		cmd_len = snprintf(
	        command,
	        sizeof(command),
	        "clang -o %s %s %s %s %s",
	        appBinary,
	        appSource,
	        appBuildOptions,
	        cflags,
	        all_optim
	    );

		if (release)
		{
		    cmd_len = add_dir_to_cmd(command, cmd_len, "src");
		    cmd_len += snprintf(
		        command + cmd_len,
		        sizeof(command) - cmd_len,
		        " -Iout/assets -Isrc"
		    );
		} else
		{
		    cmd_len += snprintf(
		        command + cmd_len,
		        sizeof(command) - cmd_len,
		        " -Lout -lgame"
		    );
		}

		mysystem(command);
	}

	return EXIT_SUCCESS;
}
