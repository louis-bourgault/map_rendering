#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include "display.h"
#include <stdint.h>
#include <stdlib.h>

void draw_line(Display *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t colour) {
    //complicated raster math
    //find waht the horizontal distance is
    int dx = abs(x1 - x0);
    //if x needs to step to the right, this is positive
    int sx = (x0 < x1) ? 1 : -1;
    //total vertical distance
    int dy = -abs(y1-y0);

    int sy = (y0 < y1) ? 1 : -1;

    int err = dx + dy; //if line is more horizontal than vertical, this is positive

    for (;;){
        if ((unsigned)x0 < (unsigned)display->width && (unsigned)y0 < (unsigned)display->height) {
            display->pixels[(size_t)y0 * (size_t)display->width + (size_t)x0] = colour;
        }

        if (x0 == x1 && y0 == y1) {
            break; //we've reached the end of the loop
        }

        int e2 = 2 * err;

        //does error say that we should move x towards x1? if err hasnt swung negative, this will be true
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }

        //ditto for y
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

int main() {
    uint16_t buffer[240*240];
    Display display = {
        240, 240, buffer
    };
    bool running = display_init(&display);

    for (int i = 0; i < 240*240; i++) {
        buffer[i] = 0x0000;
    }
    
    while (running) {
        buffer[(120*240) + 120] = 0xffc3;
        draw_line(&display, 10, 10, 230, 230, 0xffc0);
        display_present(&display);
    }

    display_shutdown(&display);
    return 0;
}


