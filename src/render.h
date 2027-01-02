#ifndef RENDER_H
#define RENDER_H
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "display.h"
#include <float.h>

typedef struct map_info {
    uint32_t version;
    int32_t tl_x;
    int32_t tl_y;
    int32_t br_x;
    int32_t br_y;
    uint32_t chunks_offset;
    uint32_t features_offset;
    uint32_t points_offset;
} map_info_t;

typedef struct {
    map_info_t map_info;
    double tl_x; //in mercator metres
    double tl_y;
    double br_x;
    double br_y;
    FILE *file;
} map_t;

typedef struct {
    int32_t tl_x;
    int32_t tl_y;
    uint32_t features_index;
    uint32_t features_count;
} chunk_info_t;

typedef struct {
    uint32_t id;
    uint32_t index_or_x;
    uint32_t len_or_y;
    uint16_t color;
    uint8_t significance;
    char type;
} feature_t;

typedef struct {
    uint16_t x;
    uint16_t y;
} point_t;

typedef struct {
    int32_t tl_x;
    int32_t tl_y;
    int32_t br_x;
    int32_t br_y;
} screen_bounds_t;

map_t* map_init();
int map_close(map_t *map);
int render_chunk(map_t *map, Display *display, screen_bounds_t screen_bounds, chunk_info_t *chunk_info);
int render_map(map_t *map, Display *display);
// double deg_to_rad(double deg);
int center_viewport_latlong(map_t *map, double lat, double lon, int32_t viewport_width, int32_t viewport_height);
int center_viewport_mercator(map_t *map, double merc_x, double merc_y, int32_t viewport_width, int32_t viewport_height);
// int32_t floor_div_double(double a, double b);

#endif