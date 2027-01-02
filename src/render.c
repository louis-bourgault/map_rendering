#include "render.h"
#include <stdio.h>
#include <math.h>
#include "shapes.h"
#define PI 3.14159265358979323846

#define MAP_PATH "/Users/louisb/Documents/code/map_rendering/output.map"

map_t* map_init() {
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

int map_close(map_t *map) {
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
    feature_t *features = malloc(sizeof(feature_t) * chunk_info->features_count);
    if (features == NULL) {
        return -1; 
    }
    fseek(map->file, map->map_info.features_offset + chunk_info->features_index * sizeof(feature_t), SEEK_SET);
    fread(features, sizeof(feature_t), chunk_info->features_count, map->file);

    for (uint32_t i = 0; i < chunk_info->features_count; i++) {
        feature_t *feature = &features[i];
        if (feature->type == 'W') {
            if (feature->len_or_y < 2) {
                continue;
            }
            point_t *points = malloc(sizeof(point_t) * feature->len_or_y);
            if (points == NULL) {
                free(features);
                return -1;
            }
            long pts_offset = (long)map->map_info.points_offset +
                              (long)feature->index_or_x * (long)sizeof(point_t);
            if (fseek(map->file, pts_offset, SEEK_SET) != 0 ||
                fread(points, sizeof(point_t), feature->len_or_y, map->file) != feature->len_or_y) {
                free(points);
                free(features);
                return -1;
            }
        
            //screen bounds are in pixels. we render the entire chunk in the screen bounds given, so need to scale
            float width  = (float)(screen_bounds.br_x - screen_bounds.tl_x);
            float height = (float)(screen_bounds.br_y - screen_bounds.tl_y);
        
            for (uint32_t j = 0; j < feature->len_or_y - 1; j++) {
                point_t p0 = points[j];
                point_t p1 = points[j + 1];
                int16_t sx0 = (int16_t)((float)screen_bounds.tl_x + ((float)p0.x / 25600.0f) * width);
                int16_t sy0 = (int16_t)((float)screen_bounds.tl_y + ((float)p0.y / 25600.0f) * height);
                int16_t sx1 = (int16_t)((float)screen_bounds.tl_x + ((float)p1.x / 25600.0f) * width);
                int16_t sy1 = (int16_t)((float)screen_bounds.tl_y + ((float)p1.y / 25600.0f) * height);
                draw_line(display, sx0, sy0, sx1, sy1, feature->color);
            }
            free(points);
        }
    }
    free(features);
    return 0;
}

static int32_t floor_div_double(double a, double b) {
    return (int32_t)floor(a / b);
}

int render_map(map_t *map, Display *display) {
    if (map == NULL || display == NULL || map->file == NULL) {
        return -1;
    }

    const int32_t CHUNK_SIZE = 256;
    const map_info_t *map_info = &map->map_info;

    int32_t map_cols = (map_info->br_x - map_info->tl_x) / CHUNK_SIZE;
    int32_t map_rows = (map_info->tl_y - map_info->br_y) / CHUNK_SIZE;
    if (map_cols <= 0 || map_rows <= 0) {
        return -1;
    }
    //since numbering is from the top left

    int32_t view_left   = map->tl_x < map_info->tl_x ? map_info->tl_x : map->tl_x;
    int32_t view_right  = map->br_x > map_info->br_x ? map_info->br_x : map->br_x;
    int32_t view_top    = map->tl_y > map_info->tl_y ? map_info->tl_y : map->tl_y;
    int32_t view_bottom = map->br_y < map_info->br_y ? map_info->br_y : map->br_y;

    if (view_left >= view_right || view_bottom >= view_top) {
        return 0; // viewport is outside the map
    }

    int32_t col_start = floor_div_double(view_left - map_info->tl_x, CHUNK_SIZE);
    int32_t col_end   = floor_div_double(view_right - 1 - map_info->tl_x, CHUNK_SIZE);
    int32_t row_start = floor_div_double(map_info->tl_y - view_top, CHUNK_SIZE);
    int32_t row_end   = floor_div_double(map_info->tl_y - (view_bottom + 1), CHUNK_SIZE);

    if (col_start < 0) col_start = 0;
    if (row_start < 0) row_start = 0;
    if (col_end >= map_cols) col_end = map_cols - 1;
    if (row_end >= map_rows) row_end = map_rows - 1;

    float view_w = (float)(map->br_x - map->tl_x);
    float view_h = (float)(map->tl_y - map->br_y);
    if (view_w <= 0.0f || view_h <= 0.0f) {
        return -1; // invalid viewport dimensions
    }

    for (int32_t row = row_start; row <= row_end; row++) {
        int32_t chunk_top = map_info->tl_y - row * CHUNK_SIZE;
        int32_t chunk_bottom = chunk_top - CHUNK_SIZE;

        for (int32_t col = col_start; col <= col_end; col++) {
            int32_t chunk_left = map_info->tl_x + col * CHUNK_SIZE;
            int32_t chunk_right = chunk_left + CHUNK_SIZE;

            int32_t chunk_index = row * map_cols + col;
            chunk_info_t chunk_info;

            long off = (long)map_info->chunks_offset + (long)chunk_index * (long)sizeof(chunk_info_t);
            if (fseek(map->file, off, SEEK_SET) != 0 || fread(&chunk_info, sizeof(chunk_info_t), 1, map->file)!=1) {
                return -1; // error reading chunk info
            }

            screen_bounds_t sb;
            sb.tl_x = (int32_t)(((float)(chunk_left - map->tl_x)/view_w) * (float)display->width);
            sb.br_x = (int32_t)(((float)(chunk_right - map->tl_x)/view_w) * (float)display->width);
            sb.tl_y = (int32_t)(((float)(map->tl_y - chunk_top)/view_h) * (float)display->height);
            sb.br_y = (int32_t)(((float)(map->tl_y - chunk_bottom)/view_h) * (float)display->height);

            if (render_chunk(map,display,sb,&chunk_info)!=0){
                return -1;
            }
        }
    }


    return 0; //it worked!
}

double deg_to_rad(double deg) {
    return deg * (PI / 180.0);
}

int center_viewport_latlong(map_t *map, double lat, double lon, int32_t viewport_width, int32_t viewport_height) {
    if (map == NULL) {
        return -1;
    }
    const double r = 6378137.0;
    double merc_x = deg_to_rad(lon) * r;
    double merc_y = r * log(tan((PI/4.0) + (deg_to_rad(lat)/2.0)));
    map->tl_x = merc_x - viewport_width * 0.5;
    map->br_x = merc_x + viewport_width * 0.5; //*0.5 instead of integer division
    map->tl_y = merc_y + viewport_height * 0.5;
    map->br_y = merc_y - viewport_height * 0.5;

    return 0;
}

int center_viewport_mercator(map_t *map, double merc_x, double merc_y, int32_t viewport_width, int32_t viewport_height) {
    if (map == NULL) {
        return -1;
    }
    map->tl_x = merc_x - viewport_width / 2;
    map->br_x = merc_x + viewport_width / 2;
    map->tl_y = merc_y + viewport_height / 2;
    map->br_y = merc_y - viewport_height / 2;

    return 0;
}

