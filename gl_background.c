#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <math.h>

#define SCREENWIDTH 1920
#define SCREENHEIGHT 1080

#define GAMESIZE 20
#define GAMEWIDTH SCREENWIDTH/GAMESIZE 
#define GAMEHEIGHT SCREENHEIGHT/GAMESIZE

void updateCell(int *cell, int x, int y, int cells[GAMEWIDTH][GAMEHEIGHT]) {
    int numNeighbors = 0;

    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue;

            int nx = x + dx;
            int ny = y + dy;

            if (nx >= 0 && nx < GAMEWIDTH && ny >= 0 && ny < GAMEHEIGHT) {
                if (cells[nx][ny] == 1) {
                    numNeighbors++;
                }
            }
        }
    }

    if (cells[x][y] == 1) {
        if (numNeighbors == 2 || numNeighbors == 3)
            *cell = 1;
        else
            *cell = 0;
    } else if (cells[x][y] == 0) {
        if (numNeighbors == 3)
            *cell = 1;
        else
            *cell = 0;
    }
}

void createCell(int* cell, int x, int y, int mouseX, int mouseY, int lastMouseX, int lastMouseY, unsigned int button) {
    int xDif = mouseX-lastMouseX;
    int yDif = mouseY-lastMouseY;
    float xStep = 0;
    float yStep = 0;

    if (abs(xDif) > 10 || abs(yDif) > 10) {
        while (fabs(lastMouseX + xStep - mouseX) > 1 || fabs(lastMouseY + yStep - mouseY) > 1) {
            xStep += (float)xDif/20;
            yStep += (float)yDif/20;

            if (lastMouseX+xStep > x*GAMESIZE && lastMouseX+xStep < x*GAMESIZE+GAMESIZE && lastMouseY+yStep > y*GAMESIZE && lastMouseY+yStep < y*GAMESIZE+GAMESIZE) {
                if (button == 256) {
                    *cell = 1;
                } else if (button == 1024) {
                    *cell = 0;
                }
            }
        }
    } else {
        if (mouseX > x*GAMESIZE && mouseX < x*GAMESIZE+GAMESIZE && mouseY > y*GAMESIZE && mouseY < y*GAMESIZE+GAMESIZE) {
            if (button == 256) {
                *cell = 1;
            } else if (button == 1024) {
                *cell = 0;
            }
        }
    }
}

void drawCell(int cell, int x, int y) {
    if (cell == 1) {
        float vert1x = ((float)x*GAMESIZE)/((float)SCREENWIDTH/2)-1.0;
        float vert1y = 1.0-((float)y*GAMESIZE)/((float)SCREENHEIGHT/2);
        float vert2x = ((float)x*GAMESIZE+GAMESIZE)/((float)SCREENWIDTH/2)-1.0;
        float vert2y = 1.0-((float)y*GAMESIZE+GAMESIZE)/((float)SCREENHEIGHT/2);

        glBegin(GL_TRIANGLES);
        glVertex2f(vert1x, vert2y);
        glVertex2f(vert1x, vert1y);
        glVertex2f(vert2x, vert1y);

        glVertex2f(vert2x, vert1y);
        glVertex2f(vert2x, vert2y);
        glVertex2f(vert1x, vert2y);
        glEnd();
    }
}

Window get_root_window(int argc, char *argv[], Display *dpy) {
    for (int i = 1; i < argc - 1; i++) {
        if (strcmp(argv[i], "--wid") == 0) {
            return (Window)strtoul(argv[i + 1], NULL, 0);
        }
    }
    return DefaultRootWindow(dpy);
}

int main(int argc, char *argv[]) {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Unable to open X display\n");
        return 1;
    }

    Window rootWin = get_root_window(argc, argv, dpy);

    GLint att[] = { GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None };
    XVisualInfo *vi = glXChooseVisual(dpy, 0, att);
    if (!vi) {
        fprintf(stderr, "No suitable GLX visual found\n");
        return 1;
    }

    Colormap cmap = XCreateColormap(dpy, rootWin, vi->visual, AllocNone);
    XSetWindowAttributes swa;
    swa.colormap = cmap;
    swa.event_mask = ExposureMask;
    swa.override_redirect = True;

    Window win = XCreateWindow(dpy, rootWin, 0, 0, SCREENWIDTH, SCREENHEIGHT, 0, vi->depth, InputOutput, vi->visual, CWColormap | CWEventMask | CWOverrideRedirect, &swa);

    // Set window below others (optional WM hint)
    Atom wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom state_below = XInternAtom(dpy, "_NET_WM_STATE_BELOW", False);
    XChangeProperty(dpy, win, wm_state, XA_ATOM, 32, PropModeReplace, (unsigned char *)&state_below, 1);
    XMapWindow(dpy, win);
    XLowerWindow(dpy, win); // Ensure it's behind everything
    XStoreName(dpy, win, "GL Desktop Background");

    GLXContext glc = glXCreateContext(dpy, vi, NULL, GL_TRUE);
    glXMakeCurrent(dpy, win, glc);

    struct timespec req = {0};
    req.tv_sec = 0;
    req.tv_nsec = 6 * 1000000L; // ~6ms (20 FPS)
    int frame = 0;

    int cells[GAMEWIDTH][GAMEHEIGHT];
    int tempCells[GAMEWIDTH][GAMEHEIGHT];

    for (int x=0; x<GAMEWIDTH; x++) {
        for (int y=0; y<GAMEHEIGHT; y++) {
            cells[x][y] = 0;
        }
    }

    Window selectedWid, selectedRoot;
    int mouseX, mouseY, lastMouseX, lastMouseY, childX, childY;
    unsigned int mask;

    while (1) {
        // Handle X11 events to keep system happy
        while (XPending(dpy)) {
            XEvent xev;
            XNextEvent(dpy, &xev);
        }

        lastMouseX = mouseX;
        lastMouseY = mouseY;
        XQueryPointer(dpy, rootWin, &selectedRoot, &selectedWid, &mouseX, &mouseY, &childX, &childY, &mask);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        for (int x=0; x<GAMEWIDTH; x++) {
            for (int y=0; y<GAMEHEIGHT; y++) {
                tempCells[x][y] = cells[x][y];
            }
        }

        glColor3f(0.5f, 0.5f, 0.5f);
        for (int x=0; x<GAMEWIDTH; x++) {
            for (int y=0; y<GAMEHEIGHT; y++) {
                if (frame % 12 == 0)
                    updateCell(&cells[x][y], x, y, tempCells);
                if (selectedWid == win) {
                    createCell(&cells[x][y], x, y, mouseX, mouseY, lastMouseX, lastMouseY, mask);
                }
                drawCell(cells[x][y], x, y);
            }
        }

        glXSwapBuffers(dpy, win);
        glFinish();  // Ensures GPU finishes before sleeping

        frame++;
        nanosleep(&req, NULL);  // Throttle frame rate
    }

    // Cleanup (never reached in this loop)
    glXMakeCurrent(dpy, None, NULL);
    glXDestroyContext(dpy, glc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);

    return 0;
}

