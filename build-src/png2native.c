#define STB_IMAGE_IMPLEMENTATION

#include "third-party/stb_image.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
	char* out_path = argv[2];
	char* name = argv[3];

	int width, height, n;
	unsigned char* data = stbi_load(argv[1], &width, &height, &n, 4);
	// printf("Image data.\n    Width: %d\n    Height: %d\n    Channels: %d\n", width, height, n);
	if (n != 4 && n != 3)
	{
		fprintf(stderr, "Could not load image as RGBA.");
		exit(1);
	}

	FILE* out = fopen(out_path, "w");

	fprintf(out, "#ifndef %s_H\n", name);
	fprintf(out, "#define %s_H\n\n", name);

	fprintf(out, "// Automatically generated - do not modify.\n\n");

	fprintf(out, "#define %s_HEIGHT %d\n", name, height);
	fprintf(out, "#define %s_WIDTH %d\n\n", name, width);

	fprintf(out, "static const u8 %s_DATA_MASK[%s_WIDTH*%s_HEIGHT] = \n", name, name, name);
	fprintf(out, "{\n");
	for (int y = 0; y < height; y++)
	{
		fprintf(out, "    ");
		for (int x = 0; x < width; x++)
		{
			int index = (y * width + x) * 4;
			unsigned char a;
			a = data[index + 3];
			fprintf(out, " 0x%x,", a);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "};\n\n");

	fprintf(out, "static const Color %s_DATA[%s_WIDTH*%s_HEIGHT] = \n", name, name, name);
	fprintf(out, "{\n");
	for (int y = 0; y < height; y++)
	{
		fprintf(out, "    ");
		for (int x = 0; x < width; x++)
		{
			int index = (y * width + x) * 4;
			unsigned char r, g, b;
			r = data[index];
			g = data[index + 1];
			b = data[index + 2];
			fprintf(out, " {.r = 0x%x, .g = 0x%x, .b = 0x%x},", r, g, b);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "};\n\n");

	fprintf(out, "#endif\n");

	fclose(out);

	printf("Succesfully created image data at '%s'.", out_path);
}
