#include "../game.h"
#include <X11/Xlib.h>
#include <stdbool.h>
#include <stdio.h>

int main()
{
	Game game = game_init();

	Display* display = XOpenDisplay(NULL);
	if (!display)
	{
		fprintf(stderr, "Could not open display.");
	}
	printf("display = %p", display);

	Window win = XCreateSimpleWindow(
	    display, XDefaultRootWindow(display), 0, 0, game.displayWidth,
	    game.displayHeight, 0, 0, 0
	);

	XWindowAttributes wa = {0};
	XGetWindowAttributes(display, win, &wa);

	XImage* image;
	image = XCreateImage(
	    display, wa.visual, wa.depth, ZPixmap, 0, (char*)game.display,
	    game.displayWidth, game.displayHeight, 32,
	    game.displayWidth * sizeof(*game.display)
	);

	printf("byte order = %s\n", image->byte_order == LSBFirst ? "LSB" : "MSB");
	printf("red mask = 0x%lx\n", wa.visual->red_mask);
	printf("green mask = 0x%lx\n", wa.visual->green_mask);
	printf("blue mask = 0x%lx\n", wa.visual->blue_mask);

	GC gc = XCreateGC(display, win, 0, NULL);

	Atom wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", False);
	XSetWMProtocols(display, win, &wm_delete_window, 1);
	XSelectInput(display, win, KeyPressMask | PointerMotionMask);
	XStoreName(display, win, "SoftRender");
	XMapWindow(display, win);

	bool quit = false;
	while (!quit)
	{
		while (XPending(display) > 0)
		{
			XEvent event = {0};
			XNextEvent(display, &event);
			switch (event.type)
			{
			case KeyPress:
			{
				switch (XLookupKeysym(&event.xkey, 0))
				{
				case 'q':
					quit = true;
					break;
				}
			}
			break;

			case MotionNotify:
			{
				// ball2 = v2f(event.xmotion.x, event.xmotion.y);
			}
			break;

			case ClientMessage:
			{
				if ((Atom)event.xclient.data.l[0] == wm_delete_window)
				{
					quit = true;
				}
			}
			break;
			}
		}

		game_update(0.0f);

		image = XCreateImage(
		    display, wa.visual, wa.depth, ZPixmap, 0, (char*)game.display,
		    game.displayWidth, game.displayHeight, 32,
		    game.displayWidth * sizeof(*game.display)
		);

		XPutImage(
		    display, win, gc, image, 0, 0, 0, 0, game.displayWidth,
		    game.displayHeight
		);
	}

	return 0;
}
