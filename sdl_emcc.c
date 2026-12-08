#if defined __EMSCRIPTEN__ && !defined SDL2
#include <SDL/SDL.h>
#include <string.h> // memcpy (not included by the SDL.h of old Emscripten)

SDL_Cursor *SDL_CreateCursor(const Uint8 *data, const Uint8 *mask,
                              int w, int h, int hot_x, int hot_y) {
    return (SDL_Cursor*)1; // pointeur bidon non NULL
}

void SDL_SetCursor(SDL_Cursor *cursor) { (void)cursor; /* no-op */ }

void SDL_FreeCursor(SDL_Cursor *cursor) { (void)cursor; /* no-op */ }

int SDL_SoftStretch(SDL_Surface *src, const SDL_Rect *srcrect,
                     SDL_Surface *dst, const SDL_Rect *dstrect) {
    SDL_Rect full_src = {0, 0, src->w, src->h};
    SDL_Rect full_dst = {0, 0, dst->w, dst->h};
    SDL_Rect *sr = srcrect ? srcrect : &full_src;
    SDL_Rect *dr = dstrect ? dstrect : &full_dst;

    if (SDL_MUSTLOCK(src)) SDL_LockSurface(src);
    if (SDL_MUSTLOCK(dst)) SDL_LockSurface(dst);

    int sbpp = src->format->BytesPerPixel;
    int dbpp = dst->format->BytesPerPixel;

    for (int y = 0; y < dr->h; y++) {
        int sy = sr->y + (y * sr->h) / dr->h;
        Uint8 *srow = (Uint8*)src->pixels + (sy * src->pitch);
        Uint8 *drow = (Uint8*)dst->pixels + ((dr->y + y) * dst->pitch);
        for (int x = 0; x < dr->w; x++) {
            int sx = sr->x + (x * sr->w) / dr->w;
            Uint8 *sp = srow + sx * sbpp;
            Uint8 *dp = drow + (dr->x + x) * dbpp;
            if (sbpp == dbpp) {
                memcpy(dp, sp, sbpp);
            } else {
                // conversion via GetRGB/MapRGB si formats différents
                Uint8 r, g, b, a;
                Uint32 pix = 0;
                memcpy(&pix, sp, sbpp);
                SDL_GetRGBA(pix, src->format, &r, &g, &b, &a);
                Uint32 outpix = SDL_MapRGBA(dst->format, r, g, b, a);
                memcpy(dp, &outpix, dbpp);
            }
        }
    }

    if (SDL_MUSTLOCK(dst)) SDL_UnlockSurface(dst);
    if (SDL_MUSTLOCK(src)) SDL_UnlockSurface(src);

    return 0;
}
#endif
