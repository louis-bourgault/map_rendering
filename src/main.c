#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include "display.h"
#include <stdint.h>
#include <stdlib.h>
#include "shapes.h"
#include <stdio.h>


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


