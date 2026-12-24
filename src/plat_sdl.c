/* Switch and Wii U: SDL2 for video and audio, the console's own storage. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#ifdef BS_SWITCH
#include <switch.h>
#endif
#include "bs.h"

#ifdef BS_SWITCH
const char *const plat_dirs[] = {"sdmc:/switch/babysmash"};
#define OUT_W 1280
#define OUT_H 720
#else
const char *const plat_dirs[] = {"fs:/vol/external01/wiiu/apps/babysmash"};
#define OUT_W 1280
#define OUT_H 720
#endif
const int plat_ndirs = 1;

static SDL_Window *win;
static SDL_Renderer *ren;
static bool quit_flag;

/* this frame's triangles, kept so a screenshot can draw them again (see plat_grab) */
static SDL_Vertex *rec;
static int rec_n, rec_cap;
static u32 rec_bg;
static bool rec_lost;

void plat_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
}

void plat_exit(void)
{
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();
}

bool plat_quit_requested(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
        if (e.type == SDL_QUIT) quit_flag = true;
    return quit_flag;
}
bool plat_power_requested(void)
{
    return false;
}
u64 plat_time_us(void)
{
    return (u64)SDL_GetTicks64() * 1000;
}

void plat_video_init(void)
{
    win = SDL_CreateWindow("BabySmash", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, OUT_W, OUT_H, 0);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
}

void plat_clear(u32 c)
{
    rec_n = 0;
    rec_lost = false;
    rec_bg = c;
    SDL_SetRenderDrawColor(ren, c >> 24, c >> 16, c >> 8, c);
    SDL_RenderClear(ren);
}

void plat_tris(const float *xy, const u32 *rgba, int n)
{
    static SDL_Vertex v[3072];
    if (n > 3072) n = 3072;
    for (int i = 0; i < n; i++) {
        const u32 c = rgba[i];
        v[i].position.x = xy[i * 2];
        v[i].position.y = xy[i * 2 + 1];
        v[i].color = (SDL_Color){(Uint8)(c >> 24), (Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c};
        v[i].tex_coord.x = v[i].tex_coord.y = 0;
    }
    SDL_RenderGeometry(ren, NULL, v, n, NULL, 0);

    if (rec_n + n > rec_cap) {
        const int cap = (rec_n + n) * 2;
        SDL_Vertex *grown = realloc(rec, (size_t)cap * sizeof *rec);
        if (!grown) {
            rec_lost = true;
            return;
        }
        rec = grown;
        rec_cap = cap;
    }
    memcpy(rec + rec_n, v, (size_t)n * sizeof *v);
    rec_n += n;
}

void plat_present(void)
{
    SDL_RenderPresent(ren);
}

/* the input library reports the 1280x720 output; the 640x480 view is centred in it */
void plat_map_pointer(float *x, float *y)
{
    const float s = (float)OUT_H / SCR_H, ox = (OUT_W - SCR_W * s) / 2;
    *x = (*x - ox) / s;
    *y = *y / s;
}

/* Draws the frame again in software. Reading the screen back does not work on Wii U:
 * SDL takes the surface's row length in pixels for bytes and returns scrambled rows. */
u32 *plat_grab(int *w, int *h)
{
    const int vh = OUT_H, vw = OUT_H * SCR_W / SCR_H;
    if (rec_lost) return NULL;
    u32 *px = malloc((size_t)vw * vh * 4);
    /* RGBA32 is R,G,B,A in memory on either byte order, which is what libpng wants */
    SDL_Surface *surf = px ? SDL_CreateRGBSurfaceWithFormatFrom(px, vw, vh, 32, vw * 4, SDL_PIXELFORMAT_RGBA32) : NULL;
    SDL_Renderer *soft = surf ? SDL_CreateSoftwareRenderer(surf) : NULL;
    bool drawn = false;
    if (soft) {
        SDL_SetRenderDrawBlendMode(soft, SDL_BLENDMODE_BLEND);
        SDL_RenderSetScale(soft, (float)vw / SCR_W, (float)vh / SCR_H);
        SDL_SetRenderDrawColor(soft, rec_bg >> 24, rec_bg >> 16, rec_bg >> 8, rec_bg);
        SDL_RenderClear(soft);
        drawn = !rec_n || SDL_RenderGeometry(soft, NULL, rec, rec_n, NULL, 0) == 0;
        drawn = SDL_RenderFlush(soft) == 0 && drawn;
        SDL_DestroyRenderer(soft);
    }
    if (surf) SDL_FreeSurface(surf);
    if (!drawn) {
        free(px);
        return NULL;
    }
    *w = vw;
    *h = vh;
    return px;
}

/* ---- audio: a software mixer of V_COUNT voices, 16-bit mono 22.05 kHz -------------- */
#define RATE 22050
static struct {
    const s16 *buf;
    u32 pos, len;
} voices[V_COUNT];
static SDL_AudioDeviceID dev;

static void mix(void *ud, Uint8 *out, int bytes)
{
    (void)ud;
    s16 *o = (s16 *)out;
    const int n = bytes / 2;
    for (int i = 0; i < n; i++) {
        int acc = 0;
        for (int v = 0; v < V_COUNT; v++)
            if (voices[v].buf) {
                acc += voices[v].buf[voices[v].pos++];
                if (voices[v].pos >= voices[v].len) voices[v].buf = NULL;
            }
        o[i] = (s16)(acc > 32767 ? 32767 : acc < -32768 ? -32768 : acc);
    }
}

void plat_audio_init(void)
{
    SDL_AudioSpec want = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 1024, .callback = mix};
    dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0);
}
void *plat_pcm_alloc(u32 bytes)
{
    return malloc(bytes);
}
void plat_pcm_free(void *p)
{
    free(p);
}
void plat_pcm_flush(void *p, u32 bytes)
{
    (void)p;
    (void)bytes;
}

/* bytes are those of the sample rate the data was made for; only 22.05 kHz is used */
void plat_voice_play(int v, const s16 *buf, u32 bytes, int rate)
{
    (void)rate;
    if (!dev) return;
    SDL_LockAudioDevice(dev);
    voices[v].buf = buf;
    voices[v].pos = 0;
    voices[v].len = bytes / 2;
    SDL_UnlockAudioDevice(dev);
}
void plat_voice_stop(int v)
{
    if (!dev) return;
    SDL_LockAudioDevice(dev);
    voices[v].buf = NULL;
    SDL_UnlockAudioDevice(dev);
}
bool plat_voice_busy(int v)
{
    return voices[v].buf != NULL;
}
