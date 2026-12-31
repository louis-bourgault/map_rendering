#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t *pixels;
} Display;

bool display_init(Display *display);
void display_present(Display *display);
void display_shutdown(Display *display);