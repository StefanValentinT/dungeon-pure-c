#include "lib/rl/raylib.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>

void img_to_data(
    const char* file_path, const char* dest_path, const char* def_name
)
{
	Image img = LoadImage(file_path);
	if (img.data == NULL)
	{
		fprintf(stderr, "[ERROR] Image file not found: %s\n", file_path);
		return;
	}

	ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
	Color* pixels = LoadImageColors(img);
	int width = img.width;
	int height = img.height;

	FILE* file = fopen(dest_path, "w");
	if (file == NULL)
	{
		fprintf(stderr, "[ERROR] Could not open file %s.\n", dest_path);
		UnloadImageColors(pixels);
		UnloadImage(img);
		return;
	}

	fprintf(file, "#ifndef DATA_%s\n", def_name);
	fprintf(file, "#define DATA_%s\n\n", def_name);
	fprintf(file, "#define %s_WIDTH %d\n", def_name, width);
	fprintf(file, "#define %s_HEIGHT %d\n\n", def_name, height);

	char prefix[256];
	snprintf(prefix, sizeof(prefix), "#define TEX_DATA_%s ", def_name);
	size_t prefix_len = strlen(prefix);

	for (int y = 0; y < height; y++)
	{
		if (y == 0)
		{
			fprintf(file, "%s", prefix);
		}
		else
		{
			for (size_t i = 0; i < prefix_len; i++)
			{
				fputc(' ', file);
			}
		}

		for (int x = 0; x < width; x++)
		{
			Color c = pixels[y * width + x];
			fprintf(file, "%u, %u, %u, %u, ", c.r, c.g, c.b, c.a);
		}

		if (y < height - 1)
		{
			fprintf(file, " \\\n");
		}
		else
		{
			fprintf(file, "\n\n");
		}
	}

	fprintf(file, "#endif\n");

	fclose(file);
	UnloadImageColors(pixels);
	UnloadImage(img);
}

bool build_textures(void)
{
	const char* images_dir = "res/images";
	const char* data_dir = "res/data";

	DIR* dir = opendir(images_dir);
	if (!dir)
		return false;

	struct dirent* entry;
	while ((entry = readdir(dir)) != NULL)
	{
		const char* filename = entry->d_name;
		size_t len = strlen(filename);

		if (strcmp(filename, ".") == 0 || strcmp(filename, "..") == 0)
			continue;

		if (len > 4 && strcmp(filename + len - 4, ".png") == 0)
		{
			char base_name[256];
			size_t base_len = len - 4;
			if (base_len >= sizeof(base_name))
				base_len = sizeof(base_name) - 1;
			strncpy(base_name, filename, base_len);
			base_name[base_len] = '\0';

			char def_name[256];
			strncpy(def_name, base_name, sizeof(def_name) - 1);
			def_name[sizeof(def_name) - 1] = '\0';

			for (size_t j = 0; j < strlen(def_name); ++j)
			{
				if (def_name[j] == '-')
					def_name[j] = '_';
				else
					def_name[j] = (char)toupper((unsigned char)def_name[j]);
			}

			char file_path[512];
			char dest_path[512];
			snprintf(
			    file_path, sizeof(file_path), "%s/%s", images_dir, filename
			);
			snprintf(
			    dest_path, sizeof(dest_path), "%s/%s.h", data_dir, base_name
			);

			printf(
			    "[INFO] Baking %s -> %s (%s)\n", file_path, dest_path, def_name
			);

			img_to_data(file_path, dest_path, def_name);
		}
	}
	closedir(dir);
	return true;
}

int main(void)
{
	if (!build_textures())
	{
		fprintf(stderr, "[ERROR] Failed to bake textures.\n");
		return 1;
	}
	return 0;
}
