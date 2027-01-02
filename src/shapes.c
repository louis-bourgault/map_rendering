#include "shapes.h"
#include <stdint.h>
#include <stdlib.h>

enum {
    CLIP_INSIDE = 0,
    CLIP_LEFT   = 1,
    CLIP_RIGHT  = 2,
    CLIP_BOTTOM = 4,
    CLIP_TOP    = 8
};

static uint8_t compute_outcode(int32_t x, int32_t y, int32_t max_x, int32_t max_y) {
    uint8_t code = CLIP_INSIDE;
    if (x < 0)          code |= CLIP_LEFT;
    else if (x > max_x) code |= CLIP_RIGHT;
    if (y < 0)          code |= CLIP_TOP;
    else if (y > max_y) code |= CLIP_BOTTOM;
    return code;
}

void draw_line(Display *display, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t colour) {
    if (display->width == 0 || display->height == 0) {
        return;
    }

    int32_t ix0 = x0;
    int32_t iy0 = y0;
    int32_t ix1 = x1;
    int32_t iy1 = y1;
    int32_t max_x = (int32_t)display->width - 1;
    int32_t max_y = (int32_t)display->height - 1;

    uint8_t out0 = compute_outcode(ix0, iy0, max_x, max_y);
    uint8_t out1 = compute_outcode(ix1, iy1, max_x, max_y);

    // Cohen-Sutherland clip so offscreen segments don't waste cycles rasterizing
    for (;;) {
        if ((out0 | out1) == 0) {
            break;
        }
        if ((out0 & out1) != 0) {
            return;
        }

        uint8_t out = out0 ? out0 : out1;
        int32_t x = 0;
        int32_t y = 0;
        int64_t cdx = (int64_t)ix1 - (int64_t)ix0;
        int64_t cdy = (int64_t)iy1 - (int64_t)iy0;

        if (out & CLIP_BOTTOM) {
            x = ix0 + (int32_t)((cdx * (max_y - iy0)) / cdy);
            y = max_y;
        } else if (out & CLIP_TOP) {
            x = ix0 + (int32_t)((cdx * (0 - iy0)) / cdy);
            y = 0;
        } else if (out & CLIP_RIGHT) {
            y = iy0 + (int32_t)((cdy * (max_x - ix0)) / cdx);
            x = max_x;
        } else {
            y = iy0 + (int32_t)((cdy * (0 - ix0)) / cdx);
            x = 0;
        }

        if (out == out0) {
            ix0 = x;
            iy0 = y;
            out0 = compute_outcode(ix0, iy0, max_x, max_y);
        } else {
            ix1 = x;
            iy1 = y;
            out1 = compute_outcode(ix1, iy1, max_x, max_y);
        }
    }

    int32_t dx = abs(ix1 - ix0);
    int32_t sx = (ix0 < ix1) ? 1 : -1;
    int32_t dy = -abs(iy1 - iy0);
    int32_t sy = (iy0 < iy1) ? 1 : -1;
    int32_t err = dx + dy;

    for (;;) {
        display->pixels[(size_t)iy0 * (size_t)display->width + (size_t)ix0] = colour;

        if (ix0 == ix1 && iy0 == iy1) {
            break;
        }

        int32_t e2 = 2 * err;

        if (e2 >= dy) {
            err += dy;
            ix0 += sx;
        }

        if (e2 <= dx) {
            err += dx;
            iy0 += sy;
        }
    }
}