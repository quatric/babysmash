/* The 3DS: citro2d triangles on both screens (the 640x480 view at half size, the touch screen
 * exact), NDSP audio, SD card storage. */
#include <stdio.h>
#include <3ds.h>
#include <citro2d.h>
#include "bs.h"

const char *const plat_dirs[] = {"sdmc:/3ds/babysmash"};
const int plat_ndirs = 1;

static C3D_RenderTarget *top, *bottom;
static bool audio_ok;
static u32 clear_color;

void plat_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
}

void plat_exit(void)
{
    if (audio_ok) ndspExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
}

bool plat_quit_requested(void)
{
    return !aptMainLoop();
}
bool plat_power_requested(void)
{
    return false;
}
u64 plat_time_us(void)
{
    return osGetTime() * 1000ULL;
}

void plat_video_init(void)
{
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    /* One object per triangle and both screens draw the frame: the start-up label and a
     * screenful of letters need far more than citro2d's default. */
    C2D_Init(65536);
    C2D_Prepare();
    top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
}

static u32 c2d(u32 c)
{
    return C2D_Color32(c >> 24, (c >> 16) & 255, (c >> 8) & 255, c & 255);
}

/* a frame is begun on the first clear; the batches go to both screens */
void plat_clear(u32 rgba)
{
    clear_color = c2d(rgba);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top, clear_color);
    C2D_TargetClear(bottom, clear_color);
}

void plat_tris(const float *xy, const u32 *rgba, int n)
{
    for (int pass = 0; pass < 2; pass++) {
        C2D_SceneBegin(pass ? top : bottom);
        const float ox = pass ? 40.0f : 0.0f; /* 320x240 centred on the 400x240 top screen */
        for (int i = 0; i + 2 < n; i += 3)
            C2D_DrawTriangle(xy[i * 2] * 0.5f + ox, xy[i * 2 + 1] * 0.5f, c2d(rgba[i]), xy[i * 2 + 2] * 0.5f + ox,
                             xy[i * 2 + 3] * 0.5f, c2d(rgba[i + 1]), xy[i * 2 + 4] * 0.5f + ox, xy[i * 2 + 5] * 0.5f,
                             c2d(rgba[i + 2]), 0);
    }
}

void plat_present(void)
{
    C3D_FrameEnd(0);
}
void plat_map_pointer(float *x, float *y)
{
    (void)x;
    (void)y;
}
u32 *plat_grab(int *w, int *h)
{
    (void)w;
    (void)h;
    return NULL;
}

/* ---- audio ------------------------------------------------------------------------- */
static ndspWaveBuf wb[V_COUNT];

void plat_audio_init(void)
{
    if (R_FAILED(ndspInit())) return; /* no DSP firmware dumped: the game stays silent */
    audio_ok = true;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for (int v = 0; v < V_COUNT; v++) {
        float mix[12] = {1.0f, 1.0f};
        ndspChnReset(v);
        ndspChnSetInterp(v, NDSP_INTERP_LINEAR);
        ndspChnSetFormat(v, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetMix(v, mix);
    }
}
void *plat_pcm_alloc(u32 bytes)
{
    return linearAlloc(bytes);
}
void plat_pcm_free(void *p)
{
    if (p) linearFree(p);
}
void plat_pcm_flush(void *p, u32 bytes)
{
    DSP_FlushDataCache(p, bytes);
}

void plat_voice_play(int v, const s16 *buf, u32 bytes, int rate)
{
    if (!audio_ok) return;
    ndspChnWaveBufClear(v);
    ndspChnSetRate(v, (float)rate);
    memset(&wb[v], 0, sizeof wb[v]);
    wb[v].data_vaddr = buf;
    wb[v].nsamples = bytes / 2;
    ndspChnWaveBufAdd(v, &wb[v]);
}
void plat_voice_stop(int v)
{
    if (audio_ok) ndspChnWaveBufClear(v);
}
bool plat_voice_busy(int v)
{
    return audio_ok && (wb[v].status == NDSP_WBUF_PLAYING || wb[v].status == NDSP_WBUF_QUEUED);
}
