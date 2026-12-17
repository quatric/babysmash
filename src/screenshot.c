/*
 * Screenshots, saved like Kid Pix for Wii does: numbered PNGs (babysmash-001.png, ...) in a
 * saves/ folder next to the app, on the SD card or, failing that, the USB drive.
 * The GX frame buffer is copied into a texture and written out with libpng.
 */
#include <stdio.h>
#include <sys/stat.h>
#ifdef BS_HAVE_PNG
#include <png.h>
#endif
#include "bs.h"

#ifdef BS_HAVE_PNG
static bool write_png(const char *path, const u32 *px, int w, int h)
{
    png_image pi;
    memset(&pi, 0, sizeof pi);
    pi.version = PNG_IMAGE_VERSION;
    pi.width = w;
    pi.height = h;
    pi.format = PNG_FORMAT_RGBA;
    const int ok = png_image_write_to_file(&pi, path, 0, px, 0, NULL);
    png_image_free(&pi);
    return ok != 0;
}
#endif

/* Call after the figures are drawn and before plat_present(). Returns the file name in
 * outname, or false when there is no writable SD / USB. */
#ifdef BS_HAVE_PNG
bool screenshot_save(char *outname, int outlen)
{
    int w, h;
    u32 *px = plat_grab(&w, &h);
    if (!px) return false;

    bool saved = false;
    for (int r = 0; r < plat_ndirs && !saved; r++) {
        char dir[160], path[200];
        mkdir(plat_dirs[r], 0777);
        snprintf(dir, sizeof dir, "%s/saves", plat_dirs[r]);
        mkdir(dir, 0777); /* ok if it already exists */
        for (int n = 1; n < 10000; n++) {
            snprintf(path, sizeof path, "%s/babysmash-%03d.png", dir, n);
            FILE *f = fopen(path, "rb");
            if (f) {
                fclose(f);
                continue;
            }
            if (write_png(path, px, w, h)) {
                snprintf(outname, outlen, "babysmash-%03d.png", n);
                saved = true;
            }
            break;
        }
    }
    free(px);
    return saved;
}
#else
bool screenshot_save(char *outname, int outlen)
{
    (void)outname;
    (void)outlen;
    return false;
}
#endif
