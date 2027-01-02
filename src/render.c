#include "render.h"
#include <stdio.h>

#define MAP_PATH "/Users/louisb/Documents/code/map_rendering/output.map"

map_t* init() {
    FILE *fptr = fopen(MAP_PATH, "rb");

    if (fptr == NULL) {
        printf("Error opening map file\n");
        return NULL;
    }

    map_t *map = malloc(sizeof(map_t));
    if (map == NULL) {
        printf("Error allocating memory for map\n");
        fclose(fptr);
        return NULL;
    }

    fread(&map->map_info, sizeof(map->map_info), 1, fptr);
    printf("Map version: %u\n", map->map_info.version);
    printf("Map bounds: (%d, %d) to (%d, %d)\n", map->map_info.tl_x, map->map_info.tl_y, map->map_info.br_x, map->map_info.br_y);
    map->file = fptr;

    return map;
}

int close(map_t *map) {
    if (map == NULL) {
        return -1;
    }

    fclose(map->file);
    free(map);
    return 0;
}

int render_chunk(map_t *map, Display *display, screen_bounds_t screen_bounds, chunk_info_t *chunk_info) {
    if (map == NULL || display == NULL || chunk_info == NULL) {
        return -1;
    }
    if (chunk_info->features_count == 0) {
        return 0; // No features to render
    }
}
