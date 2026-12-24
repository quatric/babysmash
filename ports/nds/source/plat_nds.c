/* The Nintendo DS and DSi (BlocksDS): the 3D engine draws the triangles on the touch screen (the 640x480
 * view at 256x192, exactly 0.4), the top screen shows a banner. The 16 sound channels are the voices.
 * SD card / flashcard storage through libfat. */
#include <stdio.h>
#include <malloc.h>
#include <nds.h>
#include <fat.h>
#include "bs.h"

const char *const plat_dirs[] = {"fat:/babysmash"};
const int plat_ndirs = 1;

void plat_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    const bool sd = fatInitDefault(); /* settings are optional: without a card they stay at their defaults */
    (void)sd;
    cpuStartTiming(2); /* timers 2 and 3, for plat_time_us */
}

void plat_exit(void) {}
bool plat_quit_requested(void)
{
    return false;
}
bool plat_power_requested(void)
{
    return false;
}

u64 plat_time_us(void)
{
    static u64 total;
    static u32 last;
    const u32 now = cpuGetTiming();
    total += (u32)(now - last); /* the 32-bit counter wraps every 128 s */
    last = now;
    return total * 1000000ULL / BUS_CLOCK;
}

/* ---- video ------------------------------------------------------------------------------- */
#ifdef BS_AUTOTEST
static int plays_ok, plays_fail;
#endif
static PrintConsole text_con;    /* tiles over the 3D screen */
static PrintConsole *banner_con; /* the top screen */
static bool text_dirty;
/* The geometry engine takes 2048 polygons a frame. Every triangle gets its own depth, a little nearer than
 * the one before, so the opaque 3D engine paints them in the order they were submitted. */
#define MAX_POLYS 2040
static int polys;

void plat_video_init(void)
{
    videoSetMode(MODE_0_3D);
    glInit();
    glEnable(GL_ANTIALIAS);
    glDisable(GL_TEXTURE_2D);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    /* a vertex unit is 1/8 px of 640x480: 5120 = 1.25 world units across, 3840 = 0.9375 down (y down) */
    glOrthof32(0, 5120, 3840, 0, -1 << 12, 1 << 12);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* first: consoleDemoInit() sets up whichever console is selected, so it must not meet the text layer's */
    banner_con = consoleDemoInit(); /* the other screen: a banner */
    printf("\x1b[2J\n\n\n\n     B A B Y S M A S H\n\n\n");
    printf("   Touch the bottom screen\n   or press any button.\n\n");
    printf("   L + R   options\n   START   hold 2 s to quit\n");

    /* text goes on a tile layer over the 3D screen: vector text costs ~150 polygons a letter */
    vramSetBankA(VRAM_A_MAIN_BG);
    consoleInit(&text_con, 1, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    bgSetPriority(0, 1); /* the 3D layer behind the text */
    bgSetPriority(text_con.bgId, 0);
    consoleSelect(banner_con);

    lcdMainOnBottom(); /* the 3D screen is the one that is touched */
}

void plat_clear(u32 rgba)
{
    glClearColor((rgba >> 24) >> 3, ((rgba >> 16) & 255) >> 3, ((rgba >> 8) & 255) >> 3, 31);
    glClearPolyID(63);
    glClearDepth(GL_MAX_DEPTH);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    polys = 0;
}

/* Text is queued while the frame is built and put on the tile layer all at once when it is shown: clearing the
 * layer at the start of a slow frame would leave it blank for most of the time. */
#define MAX_TEXTS 40
static struct {
    int row, col, ansi;
    char s[33];
} texts[MAX_TEXTS];
static int ntexts;

/* one line of text; (cx, y) is in the 640x480 view and a tile is 20x20 of it */
void plat_text(float cx, float y, const char *s, u32 rgba)
{
#ifdef BS_NOTEXT
    (void)cx;
    (void)y;
    (void)s;
    (void)rgba;
    return;
#endif
    const int len = (int)strlen(s);
    const int row = (int)(y * 0.05f + 0.5f);
    int col = (int)((cx - len * 10.0f) * 0.05f + 0.5f);
    if (row < 0 || row > 23 || col >= 32 || ntexts >= MAX_TEXTS) return;
    if (col < 0) col = 0;
    int n = len;
    if (col + n > 32) n = 32 - col;
    if (row == 23 && col + n > 31) n = 31 - col; /* writing the last tile would scroll the layer */
    if (n <= 0) return;
    texts[ntexts].row = row;
    texts[ntexts].col = col;
    texts[ntexts].ansi = 30 + (((rgba >> 24) & 255) >= 128 ? 1 : 0) + (((rgba >> 16) & 255) >= 128 ? 2 : 0) +
                         (((rgba >> 8) & 255) >= 128 ? 4 : 0);
    memcpy(texts[ntexts].s, s, n);
    texts[ntexts].s[n] = 0;
    ntexts++;
}

/* Rewrite the layer only when the text changed: the screen is scanned out while the tiles are written, so
 * clearing and reprinting every frame left the upper rows blank. Call in vertical blank. */
static void show_texts(void)
{
    static u32 shown;
    u32 hash = 2166136261u; /* FNV-1a of what is queued */
    for (int i = 0; i < ntexts; i++) {
        hash = (hash ^ (u32)(texts[i].row << 16 | texts[i].col << 8 | texts[i].ansi)) * 16777619u;
        for (const char *c = texts[i].s; *c; c++)
            hash = (hash ^ (u8)*c) * 16777619u;
    }
    if (!ntexts && !text_dirty) return;
    if (ntexts && text_dirty && hash == shown) {
        ntexts = 0;
        return;
    }
    shown = hash;
    consoleSelect(&text_con);
    consoleClear();
    for (int i = 0; i < ntexts; i++) {
        printf("\x1b[%d;%dH\x1b[%dm%s", texts[i].row, texts[i].col, texts[i].ansi,
               texts[i].s); /* libnds counts from 0 */
        fflush(stdout);     /* before the other console is selected again */
    }
    consoleSelect(banner_con);
    text_dirty = ntexts > 0;
    ntexts = 0;
}

/* x * 8 as an integer, without the soft-float multiply and conversion (the ARM9 has no FPU) */
static inline int fix3(float f)
{
    union
    {
        float f;
        u32 u;
    } v = {f};
    const int e = (int)((v.u >> 23) & 255) - 127 - 23 + 3;
    if (e < -24 || (v.u & 0x7FFFFFFF) < 0x00800000) return 0;
    int m = (int)((v.u & 0x7FFFFF) | 0x800000);
    m = e >= 0 ? (e > 7 ? 0x7FFF : m << e) : m >> -e;
    if (m > 0x7FFF) m = 0x7FFF; /* v16 holds +-8.0 */
    return (v.u >> 31) ? -m : m;
}

/* The vertices go in as 1/8 px of the 640x480 view; the projection (see plat_video_init) maps them on the screen. */
void plat_tris(const float *xy, const u32 *rgba, int n)
{
    glBegin(GL_TRIANGLES);
    for (int i = 0; i + 2 < n && polys < MAX_POLYS; i += 3, polys++) {
        const v16 z = (v16)(polys - 2048);
        for (int k = 0; k < 3; k++) {
            const u32 c = rgba[i + k];
            glColor3b(c >> 24, (c >> 16) & 255, (c >> 8) & 255);
            glVertex3v16(fix3(xy[(i + k) * 2]), fix3(xy[(i + k) * 2 + 1]), z);
        }
    }
    glEnd();
}

void plat_present(void)
{
#ifdef BS_AUTOTEST
    static int frames;
    static u64 prev;
    const u64 now = plat_time_us();
    frames++;
    if (frames % 10 == 0)
        printf("\x1b[14;0Hframe %d dt=%u ms polys=%d   \n", frames, (unsigned)((now - prev) / 1000), polys);
    if (frames % 10 == 0) printf("\x1b[16;0Hsounds started %d failed %d   \n", plays_ok, plays_fail);
    prev = now;
#endif
    glFlush(0);
    swiWaitForVBlank();
    show_texts();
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

/* ---- audio ------------------------------------------------------------------------------- */
static int chan[V_COUNT]; /* libnds sound ids */

static u64 ends[V_COUNT]; /* when each voice runs out (the sound chip does not say) */

void plat_audio_init(void)
{
    soundEnable();
    for (int v = 0; v < V_COUNT; v++)
        chan[v] = -1;
}

void *plat_pcm_alloc(u32 bytes)
{
    return memalign(4, bytes);
}
void plat_pcm_free(void *p)
{
    free(p);
}

/* the sound chip reads main RAM directly, so what the CPU wrote has to leave its data cache first */
void plat_pcm_flush(void *p, u32 bytes)
{
    DC_FlushRange(p, bytes);
}

bool plat_voice_busy(int v)
{
    return chan[v] >= 0 && plat_time_us() < ends[v];
}

void plat_voice_stop(int v)
{
    if (chan[v] >= 0 && plat_voice_busy(v)) soundKill(chan[v]); /* a finished channel may be someone else's now */
    chan[v] = -1;
}

void plat_voice_play(int v, const s16 *buf, u32 bytes, int rate)
{
    plat_voice_stop(v);
    chan[v] = soundPlaySample(buf, SoundFormat_16Bit, bytes, rate, 127, 64, false, 0);
#ifdef BS_AUTOTEST
    if (chan[v] >= 0)
        plays_ok++;
    else
        plays_fail++;
#endif
    ends[v] = plat_time_us() + (u64)bytes / 2 * 1000000 / rate;
}
