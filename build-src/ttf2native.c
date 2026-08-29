#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "third-party/stb_image_write.h"
#include "third-party/stb_truetype.h"
#include <stdio.h>

char* read_file(char* path)
{
	FILE* file = fopen(path, "rb");
	if (file == NULL)
	{
		fprintf(stderr, "Could not open file '%s'.\n", path);
		abort();
	}

	fseek(file, 0L, SEEK_END);
	size_t fileSize = (size_t)ftell(file);
	rewind(file);

	char* buffer = (char*)malloc(fileSize + 1);
	if (buffer == NULL)
	{
		fprintf(stderr, "Can not allocate anough memory to read '%s'.\n", path);
		abort();
	}
	size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
	if (bytesRead < fileSize)
	{
		fprintf(stderr, "Could not read entire file '%s'.\n", path);
		abort();
	}
	buffer[bytesRead] = '\0';

	fclose(file);
	return buffer;
}

#define WIDTH 256
#define HEIGHT 256
#define NUM_CHARS 95

unsigned char bitmap[WIDTH * HEIGHT];
stbtt_bakedchar cdata[NUM_CHARS]; // ASCII 32..126 is 95 glyphs

int main(int argc, char** argv)
{
	if (argc != 4)
	{
		fprintf(stderr, "Expected two arguments, but got %d.\n", argc);
		abort();
	}
	char* out_path = argv[2];
	char png_path[256];
	snprintf(png_path, 256, "%s.png", out_path); 
	char* name = argv[3];
	unsigned char* font_content = (unsigned char*)read_file(argv[1]);

	float pixel_height = 12; // 6 wide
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
		abort();
	}
	else if (n == 0)
	{
		fprintf(stderr, "No characters fit.");
		abort();
	}

	int comp = 1;
	if (!stbi_write_png(png_path, WIDTH, n, comp, bitmap, WIDTH * sizeof(bitmap[0])))
	{
	fprintf(stderr, "Could not write to '%s'.\n", out_path);
		abort();
	}

	FILE* out = fopen(out_path, "w");

	fprintf(out, "#ifndef %s_H\n", name);
	fprintf(out, "#define %s_H\n\n", name);

	fprintf(out, "// Automatically generated - do not modify.\n\n");

	fprintf(out, "#define %s_FIRST_CHAR %d\n", name, first_char);
	fprintf(out, "#define %s_WIDTH %d\n", name, WIDTH);
	fprintf(out, "#define %s_HEIGHT %d\n", name, HEIGHT);
	fprintf(
	    out,
	    "bakedchar %s_char_data[%d] = {\n",
	    name, NUM_CHARS
	);
	for (int i = 0; i < NUM_CHARS; i++)
	{
		fprintf(
		    out,
		    "    { .x0 = %d, .y0 = %d, .x1 = %d, .y1 = %d, .xoff = %f, .yoff = %f, .xadvance = %f },\n",
		    cdata[i].x0, cdata[i].y0, cdata[i].x1, cdata[i].y1, cdata[i].xoff, cdata[i].yoff,
		    cdata[i].xadvance
		);
	}
	fprintf(out, "};\n");
	fprintf(out, "unsigned char %s_data[%d] = {\n", name, WIDTH * HEIGHT);

	int pixels_count = WIDTH * n;
	int row_size = WIDTH;
	for (int i = 0; i < pixels_count;)
	{
		fprintf(out, "    ");
		for (int j = 0; j < row_size && i < pixels_count; j++, i++)
		{
			// if (bitmap[i] > 128)
			// {
			// 	fprintf(out, "0x1,");
			// }
			// else
			// {
				fprintf(out, " %d,", bitmap[i] > 100 ? 255 : 0);
			// }
		}
		fprintf(out, "\n");
	}
	fprintf(out, "};\n\n");

	fprintf(out, "#endif\n");

	fclose(out);

	printf("Succesfully created bitmap at '%s'.", out_path);
}
