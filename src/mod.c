#ifndef MOD_H
#define MOD_H

// #include "janet.h"

#endif
#if __INCLUDE_LEVEL__ == 0
/*
#include <assert.h>

JanetTable* janet_env;
char* program;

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

void mod_init(){
	janet_init();
	JanetTable *replacements = janet_table(0); 
	janet_env = janet_core_env(NULL);
	Janet out;
	janet_dostring(janet_env, "(sandbox :all)", "nosource", &out);
	program = read_file("scripts/example.janet");
}

void mod_run(){
	Janet out;
	int success = janet_dostring(janet_env, program, "example.janet", &out);
	
	Janet value;
	JanetBindingType result = janet_resolve(janet_env, janet_csymbol("hello"), &value);
	assert(result == JANET_BINDING_DEF);
	JanetFunction* fun = janet_unwrap_function(value);
}
*/
#endif
