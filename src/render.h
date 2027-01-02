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

map_t* init();
int close(map_t *map);

#endif