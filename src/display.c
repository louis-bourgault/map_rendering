#include "display.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>

SDL_Window *window;
SDL_Renderer *renderer;

#define BYTES_PER_PIXEL 2

bool display_init(Display *display) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow("SDL3 macOS", display->width, display->height, 0);
    if (!window) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    return true;
}

void display_shutdown(Display *display) {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void display_present(Display *display) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            display_shutdown(display);
        }
    }

    //render the bytes to the display
    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STATIC, display->width, display->height);
    SDL_UpdateTexture(
        texture, NULL, display->pixels,
        display->width * (int)sizeof(*display->pixels)
    );    
    SDL_RenderTexture(renderer, texture, NULL,NULL);
    SDL_RenderPresent(renderer);
}

