#include <X11/Xlib.h>
#include <stdio.h>

int main(void)
{
	Display* display;
	Window window;
	XEvent event;

	display = XOpenDisplay(NULL);

	if (display == NULL)
	{
		fprintf(stderr, "Cannot open X display\n");
		return 1;
	}

	window = XCreateSimpleWindow(
	    display, DefaultRootWindow(display), 100, 100, // x, y
	    800, 600,                                      // width, height
	    1,                                             // border width
	    BlackPixel(display, 0), WhitePixel(display, 0)
	);

	XSelectInput(display, window, ExposureMask | KeyPressMask);

	XMapWindow(display, window);
	XFlush(display);

	while (1)
	{
		XNextEvent(display, &event);

		if (event.type == KeyPress)
			break;
	}

	XDestroyWindow(display, window);
	XCloseDisplay(display);

	return 0;
}
