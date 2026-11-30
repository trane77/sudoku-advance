// Headless screenshot harness on libmgba.
// Usage: shot ROM PLAN OUTDIR   -- PLAN lines: "<frame> <KEY>" (tap) or "<frame> <name>" (save OUTDIR/<name>.png, 2x)
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <png.h>
#include <stdio.h>
#include <string.h>

static uint32_t buf[256 * 256];

int main(int argc, char **argv)
{
    if (argc != 4) { fprintf(stderr, "usage: shot ROM PLAN OUTDIR\n"); return 1; }
    struct mCore *c = mCoreFind(argv[1]);
    if (!c) { fprintf(stderr, "cannot load %s\n", argv[1]); return 1; }
    c->init(c);
    mCoreInitConfig(c, NULL);
    unsigned w, h;
    c->desiredVideoDimensions(c, &w, &h);
    c->setVideoBuffer(c, (void *)buf, w);
    mCoreLoadFile(c, argv[1]);
    c->reset(c);

    static const char *KEYS[] = { "A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L" };
    FILE *p = fopen(argv[2], "r");
    if (!p) { perror(argv[2]); return 1; }
    int at, f = 0, keys = 0, release = -1;
    char what[64];
    while (fscanf(p, "%d %63s", &at, what) == 2) {
        for (; f < at; f++) {
            if (f == release) keys = 0;
            c->setKeys(c, keys);
            c->runFrame(c);
        }
        int k = -1;
        for (int i = 0; i < 10; i++) if (!strcmp(what, KEYS[i])) k = i;
        if (k >= 0) { keys = 1 << k; release = f + 3; continue; }  // hold 3 frames

        static uint32_t out[512 * 512];
        for (unsigned y = 0; y < h * 2; y++)
            for (unsigned x = 0; x < w * 2; x++)
                out[y * w * 2 + x] = buf[(y / 2) * w + x / 2] | 0xFF000000;  // XBGR8 -> opaque RGBA bytes
        char fn[512];
        snprintf(fn, sizeof fn, "%s/%s.png", argv[3], what);
        png_image img = { .version = PNG_IMAGE_VERSION, .width = w * 2, .height = h * 2, .format = PNG_FORMAT_RGBA };
        if (!png_image_write_to_file(&img, fn, 0, out, 0, NULL)) { fprintf(stderr, "%s: %s\n", fn, img.message); return 1; }
    }
    return 0;
}
