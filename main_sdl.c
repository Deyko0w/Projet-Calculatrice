#include <SDL/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#define NATIVE_W 320
#define NATIVE_H 240

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "Erreur SDL_Init : %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

#ifdef TARGET_ARM
    const SDL_VideoInfo* info = SDL_GetVideoInfo();
    int bpp = info ? info->vfmt->BitsPerPixel : 16;
    SDL_Surface* screen = SDL_SetVideoMode(NATIVE_W, NATIVE_H, bpp, SDL_SWSURFACE | SDL_ANYFORMAT | SDL_FULLSCREEN);
    SDL_Surface* buffer = screen;
#else
    int scale = 2;
    SDL_Surface* screen = SDL_SetVideoMode(NATIVE_W * scale, NATIVE_H * scale, 32, SDL_SWSURFACE);
    SDL_Surface* buffer = SDL_CreateRGBSurface(SDL_SWSURFACE, NATIVE_W, NATIVE_H, 32,
                                               screen->format->Rmask,
                                               screen->format->Gmask,
                                               screen->format->Bmask,
                                               screen->format->Amask);
#endif

    if (!screen || !buffer) {
        fprintf(stderr, "Erreur initialisation surfaces : %s\n", SDL_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_ShowCursor(SDL_DISABLE);

    // Initialisation des couleurs
    Uint32 bg_red   = SDL_MapRGB(buffer->format, 255, 0, 0);
    Uint32 bg_blue  = SDL_MapRGB(buffer->format, 0, 128, 255);
    Uint32 bg_green = SDL_MapRGB(buffer->format, 0, 200, 80);
    Uint32 current_color = bg_red;

    int running = 1;
    SDL_Event event;

    while (running) {
        // --- GESTION DES ÉVÉNEMENTS ---
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = 0;
                    break;

                case SDL_KEYDOWN:
                    printf("Touche pressée : sym=%d (0x%X), scancode=%d\n", 
                           event.key.keysym.sym, 
                           event.key.keysym.sym, 
                           event.key.keysym.scancode);

                    switch (event.key.keysym.sym) {
                        case SDLK_ESCAPE:
                        case SDLK_q:
                            running = 0; // Quitter avec Echap ou Q
                            break;
                        case SDLK_UP:
                        case SDLK_KP8:
                            current_color = bg_blue;
                            break;
                        case SDLK_DOWN:
                        case SDLK_KP2:
                            current_color = bg_green;
                            break;
                        default:
                            current_color = bg_red;
                            break;
                    }
                    break;

                default:
                    break;
            }
        }

        // --- RENDU ---
        SDL_FillRect(buffer, NULL, current_color);

#ifndef TARGET_ARM
        SDL_SoftStretch(buffer, NULL, screen, NULL);
        SDL_Flip(screen);
#else
        SDL_Flip(screen);
#endif

        SDL_Delay(16); // ~60 FPS
    }

#ifndef TARGET_ARM
    SDL_FreeSurface(buffer);
#endif
    SDL_Quit();
    return EXIT_SUCCESS;
}
