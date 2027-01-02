#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include "display.h"
#include <stdint.h>
#include <stdlib.h>
#include "shapes.h"
#include <stdio.h>
#include "render.h"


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
        map_t *map = map_init();
        if (map == NULL) {
            printf("Failed to initialize map\n");
            return -1;
        }
        center_viewport_latlong(map, -33.971911, 116.122795, 300,300);
        render_map(map, &display);
        map_close(map);
        display_present(&display);
    }

    display_shutdown(&display);
    return 0;
}


