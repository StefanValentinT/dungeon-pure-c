#include "plug.c"

#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

const char *libplug_file = "build/libplug.so";
void *libplug = NULL;
plug_init_fun plug_init = NULL;
plug_update_fun plug_update = NULL;
plug_should_exit_fun plug_should_exit = NULL;
plug_should_reload_fun plug_should_reload = NULL;
plug_on_hot_reload_fun plug_on_hot_reload = NULL;
plug_exit_fun plug_exit = NULL;
Plug plug = {0};

#define LOAD_FUNC(lib, name, target, err)                                      \
	load_function((lib), (name), (void **)&(target), (err))

void load_function(void *lib, const char *name, void **target_ptr, bool *err)
{
	*(void **)(target_ptr) = dlsym(lib, name);

	if (*target_ptr == NULL)
	{
		fprintf(stderr, "Error: Could not find %s\n", name);
		*err = true;
	}
}

bool reload_libplug(void)
{
	if (libplug != NULL)
		dlclose(libplug);
	libplug = dlopen(libplug_file, RTLD_NOW);

	bool err = false;

	if (libplug == NULL)
	{
		fprintf(
		    stderr, "Error: Could not load %s:\n %s", libplug_file, dlerror()
		);
	}

	LOAD_FUNC(libplug, "plug_init", plug_init, &err);
	LOAD_FUNC(libplug, "plug_update", plug_update, &err);
	LOAD_FUNC(libplug, "plug_should_exit", plug_should_exit, &err);
	LOAD_FUNC(libplug, "plug_should_reload", plug_should_reload, &err);
	LOAD_FUNC(libplug, "plug_on_hot_reload", plug_on_hot_reload, &err);
	LOAD_FUNC(libplug, "plug_exit", plug_exit, &err);

	return !err;
}

int main(void)
{
	if (!reload_libplug())
		return EXIT_FAILURE;

	plug_init(&plug, false);

	while (!plug_should_exit(&plug))
	{
		if (plug_should_reload(&plug))
		{
			if (!reload_libplug())
				return EXIT_FAILURE;
			else
			{
				plug_on_hot_reload(&plug);
				printf("Sucessfully reloaded application with current state.\n"
				);
			}
		}

		plug_update(&plug);
	}

	plug_exit(&plug);

	return 0;
}
