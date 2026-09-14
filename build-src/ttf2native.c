#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "third-party/stb_image_write.h"
#include "third-party/stb_truetype.h"
#include <stdio.h>
#include <string.h>

char* read_file(char* path)
{
	FILE* file = fopen(path, "rb");
	if (file == NULL)
	{
		fprintf(stderr, "Could not open file '%s'.\n", path);
		exit(1);
	}

	fseek(file, 0L, SEEK_END);
	size_t fileSize = (size_t)ftell(file);
	rewind(file);

	char* buffer = (char*)malloc(fileSize + 1);
	if (buffer == NULL)
	{
		fprintf(stderr, "Can not allocate anough memory to read '%s'.\n", path);
		exit(1);
	}
	size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
	if (bytesRead < fileSize)
	{
		fprintf(stderr, "Could not read entire file '%s'.\n", path);
		exit(1);
	}
	buffer[bytesRead] = '\0';

	fclose(file);
	return buffer;
}

#define WIDTH 512
#define HEIGHT 512
#define PIXEL_HEIGHT 12
#define NUM_CHARS 95

unsigned char bitmap[WIDTH * HEIGHT];
stbtt_bakedchar cdata[NUM_CHARS]; // ASCII 32..126 is 95 glyphs

int main(int argc, char** argv)
{
	if (argc != 4 && argc != 6)
	{
		fprintf(stderr, "Expected 3 or 5 arguments, but got %d.\n", argc);
		exit(1);
	}

	float pixel_height = 32;
	if (strcmp(argv[4], "-s") == 0)
	{
		pixel_height = strtof(argv[5], NULL);
	}
	fprintf(stderr, "Font rendered with height %.0fpx.\n", pixel_height);

	char* out_path = argv[2];
	char png_path[256];
	snprintf(png_path, 256, "%s.png", out_path);
	char* name = argv[3];
	unsigned char* font_content = (unsigned char*)read_file(argv[1]);

	int first_char = 32;
	int n = stbtt_BakeFontBitmap(
	    font_content, 0, pixel_height, bitmap, WIDTH, HEIGHT, first_char, NUM_CHARS, cdata
	);
	if (n < 0)
	{
		fprintf(
		    stderr, "Failed to load bitmap, not enough space to fit all characters, %d left over.",
		    NUM_CHARS + n
		);
		exit(1);
	}
	else if (n == 0)
	{
		fprintf(stderr, "No characters fit.");
		exit(1);
	}

	int8_t min_xoff = 0;
	int8_t min_yoff = 0;

	for (int i = 0; i < NUM_CHARS; i++)
	{
		if (cdata[i].xoff < min_xoff)
			min_xoff = cdata[i].xoff;

		if (cdata[i].yoff < min_yoff)
			min_yoff = cdata[i].yoff;
	}

	int comp = 1;
	if (!stbi_write_png(png_path, WIDTH, n, comp, bitmap, WIDTH * sizeof(bitmap[0])))
	{
		fprintf(stderr, "Could not write to '%s'.\n", out_path);
		exit(1);
	}

	FILE* out = fopen(out_path, "w");

	fprintf(out, "#ifndef %s_H\n", name);
	fprintf(out, "#define %s_H\n\n", name);

	fprintf(out, "// Automatically generated - do not modify.\n\n");

	fprintf(out, "#define %s_FIRST_CHAR %d\n", name, first_char);
	fprintf(out, "#define %s_WIDTH %d\n", name, WIDTH);
	fprintf(out, "#define %s_HEIGHT %d\n\n", name, HEIGHT);

	fprintf(out, "#define %s_MIN_XOFF %d\n", name, min_xoff);
	fprintf(out, "#define %s_MIN_YOFF %d\n\n", name, min_yoff);

	fprintf(out, "static const bakedchar %s_CHAR_DATA[%d] = {\n", name, NUM_CHARS);
	for (int i = 0; i < NUM_CHARS; i++)
	{
		fprintf(
		    out,
		    "    { .x0 = %d, .y0 = %d, .x1 = %d, .y1 = %d, .xoff = %d, .yoff = %d, .xadvance = %f },\n",
		    (int32_t)cdata[i].x0, (int32_t)cdata[i].y0, (uint32_t)cdata[i].x1, (int32_t)cdata[i].y1,
		    (int32_t)cdata[i].xoff, (int32_t)cdata[i].yoff, cdata[i].xadvance
		);
	}
	fprintf(out, "};\n");
	fprintf(out, "static const unsigned char %s_DATA[%d] = {\n", name, WIDTH * HEIGHT);

	int pixels_count = WIDTH * n;
	int row_size = WIDTH;
	for (int i = 0; i < pixels_count;)
	{
		fprintf(out, "    ");
		for (int j = 0; j < row_size && i < pixels_count; j++, i++)
		{
			fprintf(out, " %d,", bitmap[i]);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "};\n\n");

	fprintf(out, "#endif\n");

	fclose(out);

	printf("Succesfully created bitmap at '%s'.", out_path);
}
