/* The Wii: GRRLIB video, ASND audio, libfat storage and the system callbacks. */
#include <stdio.h>
#include <malloc.h>
#include <fat.h>
#include <ogcsys.h>
#include <asndlib.h>
#include <wiiuse/wpad.h>
#include "bs.h"

const char *const plat_dirs[] = {"sd:/apps/babysmash", "usb:/apps/babysmash"};
const int plat_ndirs = 2;

static volatile bool quit_flag, power_flag;
static void sys_reset_cb(void)
{
    quit_flag = true;
}
static void sys_power_cb(void)
{
    power_flag = true;
}
static void wpad_power_cb(s32 chan)
{
    (void)chan;
    power_flag = true;
}

void plat_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    fatInitDefault();
    SYS_SetResetCallback(sys_reset_cb);
    SYS_SetPowerCallback(sys_power_cb);
}

void plat_exit(void)
{
    GRRLIB_Exit();
    if (power_flag) SYS_ResetSystem(SYS_POWEROFF, 0, 0);
}

bool plat_quit_requested(void)
{
    return quit_flag;
}
bool plat_power_requested(void)
{
    return power_flag;
}
u64 plat_time_us(void)
{
    return ticks_to_microsecs(gettime());
}

void plat_video_init(void)
{
    GRRLIB_Init();
    GRRLIB_SetAntiAliasing(true);
    GRRLIB_SetBlend(GRRLIB_BLEND_ALPHA);
    WPAD_SetPowerButtonCallback(wpad_power_cb);
}

void plat_clear(u32 rgba)
{
    GRRLIB_FillScreen(rgba);
}

void plat_tris(const float *xy, const u32 *rgba, int n)
{
    static guVector v[3072];
    if (n > 3072) n = 3072;
    for (int i = 0; i < n; i++) {
        v[i].x = xy[i * 2];
        v[i].y = xy[i * 2 + 1];
        v[i].z = 0;
    }
    GRRLIB_GXEngine(v, (u32 *)rgba, n, GX_TRIANGLES);
}

void plat_present(void)
{
    GRRLIB_Render();
}
void plat_map_pointer(float *x, float *y)
{
    (void)x;
    (void)y;
}

u32 *plat_grab(int *ow, int *oh)
{
    const int w = rmode->fbWidth, h = rmode->efbHeight;
    GRRLIB_texImg *tex = GRRLIB_CreateEmptyTexture(w, h);
    if (!tex) return NULL;
    GRRLIB_Screen2Texture(0, 0, tex, false);
    GX_DrawDone();                                /* EFB copy finished ... */
    DCInvalidateRange(tex->data, (u32)w * h * 4); /* ... and CPU cache refreshed */
    u32 *px = (u32 *)malloc((size_t)w * h * 4);
    if (px)
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                px[y * w + x] = GRRLIB_GetPixelFromtexImg(x, y, tex) | 0xff; /* opaque RGBA */
    GRRLIB_FreeTexture(tex);
    *ow = w;
    *oh = h;
    return px;
}

void plat_audio_init(void)
{
    ASND_Init();
    ASND_Pause(0);
}
void *plat_pcm_alloc(u32 bytes)
{
    return memalign(32, bytes);
}
void plat_pcm_free(void *p)
{
    free(p);
}
void plat_pcm_flush(void *p, u32 bytes)
{
    DCFlushRange(p, bytes);
}
void plat_voice_play(int voice, const s16 *buf, u32 bytes, int rate)
{
    ASND_StopVoice(voice);
    ASND_SetVoice(voice, VOICE_MONO_16BIT, rate, 0, (void *)buf, bytes, 255, 255, NULL);
}
void plat_voice_stop(int voice)
{
    ASND_StopVoice(voice);
}
bool plat_voice_busy(int voice)
{
    return ASND_StatusVoice(voice) == SND_WORKING;
}
