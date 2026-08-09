#define NOB_IMPLEMENTATION

#include "nob.h"
#include <stdio.h>
#include <string.h>

// #define RELEASE

void add_shared_config(Nob_Cmd* cmd)
{
	nob_cmd_append(cmd, "-std=c99", "-Wall", "-Wextra", "-Wpedantic");
	nob_cmd_append(cmd, "-Ilib", "-Ilib/rl/", "-Ilib/./", "-Isrc");
	nob_cmd_append(cmd, "-framework", "Cocoa");
	nob_cmd_append(cmd, "-framework", "OpenGL");
	nob_cmd_append(cmd, "-framework", "IOKit");
	nob_cmd_append(cmd, "-framework", "CoreVideo");
}

void add_source_files(Nob_Cmd* cmd, const char* dir_path)
{
	Nob_File_Paths children = {0};
	if (!nob_read_entire_dir(dir_path, &children))
		return;

	for (size_t i = 0; i < children.count; ++i)
	{
		const char* filename = children.items[i];

		if (strcmp(filename, ".") == 0 || strcmp(filename, "..") == 0)
			continue;

		const char* full_path = nob_temp_sprintf("%s/%s", dir_path, filename);

		Nob_File_Type type = nob_get_file_type(full_path);
		if (type == NOB_FILE_DIRECTORY)
		{
			add_source_files(cmd, full_path);
		}
		else if (type == NOB_FILE_REGULAR)
		{
			if (strcmp(filename, "main.c") == 0)
				continue;

			if (nob_sv_end_with(nob_sv_from_cstr(filename), ".c"))
			{
				nob_cmd_append(cmd, full_path);
			}
		}
	}

	nob_da_free(children);
}

int main(int argc, char** argv)
{
	NOB_GO_REBUILD_URSELF(argc, argv);

	Nob_Cmd cmd = {0};

	if (!nob_mkdir_if_not_exists("build"))
		return 1;
	if (!nob_mkdir_if_not_exists("res/data"))
		return 1;

	nob_cmd_append(&cmd, "clang");
	nob_cmd_append(&cmd, "-o", "build/bake_textures");
	nob_cmd_append(&cmd, "bake_textures.c");
	nob_cmd_append(&cmd, "./lib/rl/libraylib.dylib");
	add_shared_config(&cmd);

	if (!nob_cmd_run_sync(cmd))
		return 1;

	cmd.count = 0;
	nob_cmd_append(&cmd, "./build/bake_textures");
	if (!nob_cmd_run_sync(cmd))
		return 1;
	cmd.count = 0;

#ifdef RELEASE
	nob_log(NOB_INFO, "BUILDING APPLICATION FOR RELEASE.");

	nob_cmd_append(&cmd, "clang");
	nob_cmd_append(&cmd, "-o", "build/game_release");
	nob_cmd_append(&cmd, "-DRELEASE");

	add_source_files(&cmd, children);

	nob_cmd_append(&cmd, "./lib/rl/libraylib.a");
	nob_cmd_append(&cmd, "-O3");
	add_shared_config(&cmd);

	if (!nob_cmd_run_sync(cmd))
		return 1;

#else
	nob_log(NOB_INFO, "BUILDING DEVELOPMENT VERSION.");

	nob_cmd_append(&cmd, "clang");
	nob_cmd_append(&cmd, "-o", "build/libplug.so");
	nob_cmd_append(&cmd, "-shared", "-fPIC");

	add_source_files(&cmd, "src");

	nob_cmd_append(&cmd, "./lib/rl/libraylib.dylib");
	nob_cmd_append(&cmd, "-O0");
	add_shared_config(&cmd);

	if (!nob_cmd_run_sync(cmd))
		return 1;

	cmd.count = 0;

	nob_cmd_append(&cmd, "clang");
	nob_cmd_append(&cmd, "-o", "build/game");
	nob_cmd_append(&cmd, "src/main.c");
	nob_cmd_append(&cmd, "./lib/rl/libraylib.dylib");
	nob_cmd_append(&cmd, "-O0");
	add_shared_config(&cmd);

	if (!nob_cmd_run_sync(cmd))
		return 1;
#endif

	nob_cmd_free(cmd);
	return 0;
}
