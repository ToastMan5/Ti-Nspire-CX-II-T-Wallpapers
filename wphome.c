/* wphome v3: Home-screen wallpaper with transparent panels and a wallpaper menu for TI-Nspire CX II, OS 6.2.0.333 + Ndless.
 *
 * Hooks the OS's 16-bit rectangle fill (0x100343b0). When the fill is the Home
 * screen's black body background (called from homescreenframe.c, return address
 * 0x103159f0, x=0 y=23 w=320, colour 0), the wallpaper pixels are copied into
 * the screen buffer instead. Every other fill runs the original OS code.
 *
 * Wallpaper: /documents/wallpaper.bin.tns, raw RGB565 little-endian, 320x240
 * (153600 bytes), made by make_wallpaper.py.
 * RAM-only patch: restart the calculator to remove it. */
#include <libndls.h>
#include <hook.h>
#include <stdio.h>
#include <string.h>

#define TARGET     0x100343b0u
#define WORD0      0xe92d4ff0u
#define WORD1      0xe24dd014u
#define HOME_CALL  0x103159f0u   /* Home body background fill (homescreenframe.c) */
#define ROW_CALL   0x103181c0u   /* black panel header / row backgrounds (homescreenframe.c) */
#define LABEL_CALL 0x105fe300u   /* black icon-label background (uilabelwidget.c) */

/* How dark the panels are over the wallpaper, 0..16. 0 = fully transparent,
 * 16 = solid black. Text is drawn on top either way. Try 3-6 if text is hard to read. */
#define SHADE 0
#define W 320
#define H 240

#define MAGIC 0x57504833u        /* "WPH3": identifies a compatible resident copy */

/* Everything the hook reads lives in one struct, so a second run of this program
 * can find the resident copy's struct and swap the image in place. */
struct ctl {
    unsigned magic;
    volatile unsigned loaded;
    unsigned screen_base;        /* address of the screen back buffer, learnt from the body fill */
    unsigned short wp[W * H];
};
static struct ctl ctl = { MAGIC, 0, 0, { 0 } };

static unsigned short shade(unsigned short p)
{
    if (SHADE == 0) return p;
    {
        unsigned k = 16 - SHADE;
        unsigned r = (((p >> 11) & 31) * k) >> 4;
        unsigned g = (((p >> 5) & 63) * k) >> 4;
        unsigned b = ((p & 31) * k) >> 4;
        return (unsigned short)((r << 11) | (g << 5) | b);
    }
}

void _exit(int);

HOOK_DEFINE(wp_hook)
{
    unsigned *r = HOOK_SAVED_REGS(wp_hook);                 /* r0..r12, lr */
    unsigned sp0 = (unsigned)HOOK_SAVED_SP(wp_hook) + 14 * 4;   /* sp at entry */
    unsigned cl = *(unsigned *)(sp0 + 12);                  /* who called the fill */
    if (ctl.loaded && (cl == HOME_CALL || cl == ROW_CALL || cl == LABEL_CALL)) {
        unsigned *dc = (unsigned *)r[0];
        unsigned short *base = (unsigned short *)dc[0x20 / 4];
        unsigned stride = dc[0x24 / 4];
        unsigned col = dc[0x38 / 4] & 0xffff;
        if (base && stride == W && col == 0 && dc[0x34 / 4] == 0) {
            if (cl == HOME_CALL) {
                if (r[1] == 0 && r[2] == 23 && r[3] == W) {
                    unsigned y;
                    ctl.screen_base = (unsigned)base;
                    for (y = 23; y < H; y++)
                        memcpy(base + y * stride, ctl.wp + y * W, W * 2);
                    HOOK_RESTORE(wp_hook);
                    __asm volatile("bx lr");
                }
            } else if (ctl.screen_base) {
                unsigned w = r[3], h = *(unsigned *)sp0;
                unsigned short *dst = base + r[2] * stride + r[1];
                if ((unsigned)dst >= ctl.screen_base && w && h && w <= W && h <= H) {
                    unsigned idx = ((unsigned)dst - ctl.screen_base) >> 1;
                    unsigned sy = (idx * 3277) >> 20;            /* idx / 320 without a divide */
                    unsigned sx, i, j;
                    while (sy * W > idx) sy--;
                    while ((sy + 1) * W <= idx) sy++;
                    sx = idx - sy * W;
                    if (sx + w <= W && sy + h <= H) {
                        for (j = 0; j < h; j++)
                            for (i = 0; i < w; i++)
                                dst[j * W + i] = shade(ctl.wp[(sy + j) * W + sx + i]);
                        HOOK_RESTORE(wp_hook);
                        __asm volatile("bx lr");
                    }
                }
            }
        }
    }
    HOOK_RESTORE_RETURN(wp_hook);
}

/* ---- wallpaper files -------------------------------------------------------
 * /documents/wallpapers/wp1.bin.tns ... wp40.bin.tns   (made by make_wallpaper.py)
 * /documents/wallpaper.bin.tns                          (older single-file setup)  */
#define MAXFILES 41
static char paths[MAXFILES][48];
static char names[MAXFILES][16];
static int nfiles;

static long file_size(const char *path)
{
    unsigned char buf[2048];
    long n = 0;
    size_t k;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    while ((k = fread(buf, 1, sizeof buf, f)) > 0) n += (long)k;
    fclose(f);
    return n;
}

static void scan_files(void)
{
    int i;
    nfiles = 0;
    for (i = 1; i <= 40; i++) {
        snprintf(paths[nfiles], sizeof paths[0], "/documents/wallpapers/wp%d.bin.tns", i);
        if (file_size(paths[nfiles]) == W * H * 2) {
            snprintf(names[nfiles], sizeof names[0], "wp%d", i);
            nfiles++;
        }
    }
    snprintf(paths[nfiles], sizeof paths[0], "/documents/wallpaper.bin.tns");
    if (file_size(paths[nfiles]) == W * H * 2) {
        snprintf(names[nfiles], sizeof names[0], "wallpaper");
        nfiles++;
    }
}

/* Copy a wallpaper into the (possibly resident) control block. The file's size is
 * checked first, so a bad file can never leave a half-written image. */
static int load_into(struct ctl *rc, const char *path)
{
    unsigned char buf[4096];
    unsigned char *dst = (unsigned char *)rc->wp;
    unsigned off = 0;
    FILE *f;
    if (file_size(path) != W * H * 2) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    while (off < W * H * 2) {
        unsigned want = W * H * 2 - off;
        size_t k;
        if (want > sizeof buf) want = sizeof buf;
        k = fread(buf, 1, want, f);
        if (!k) break;
        memcpy(dst + off, buf, k);
        off += (unsigned)k;
    }
    fclose(f);
    rc->loaded = (off == W * H * 2);
    return rc->loaded;
}

static void menu(struct ctl *rc)
{
    int cur = 0;
    char msg[96];
    for (;;) {
        int r;
        snprintf(msg, sizeof msg, "%s   (%d of %d)\nApply = use it now. Next = show another.", names[cur], cur + 1, nfiles);
        r = show_msgbox_3b("Wallpapers", msg, "Apply", "Next", "Quit");
        if (r == 1) {
            if (load_into(rc, paths[cur]))
                show_msgbox("Wallpapers", "Applied. Go to the Home screen.");
            else
                show_msgbox("Wallpapers", "Could not load that file.");
            return;
        } else if (r == 2) {
            cur = (cur + 1) % nfiles;
        } else {
            return;
        }
    }
}

int main(void)
{
    volatile unsigned *t = (volatile unsigned *)TARGET;
    struct ctl *rc;

    scan_files();
    if (!nfiles) {
        show_msgbox("wphome", "No wallpapers found. Put wp1.bin.tns in /documents/wallpapers/ (or wallpaper.bin.tns in Documents).");
        return 1;
    }

    if (t[0] == 0xE51FF004u) {
        /* Already installed by an earlier run: find that copy's control block. It is at the
         * same distance from its hook as ours is from our hook. */
        unsigned resident_hook = t[1];
        unsigned addr = resident_hook - (unsigned)wp_hook + (unsigned)&ctl;
        if (addr < 0x10000000u || addr >= 0x18000000u || (addr & 3) || ((struct ctl *)addr)->magic != MAGIC) {
            show_msgbox("wphome", "A different version is already installed. Restart the calculator, then run wphome again.");
            return 1;
        }
        rc = (struct ctl *)addr;
        menu(rc);
        return 0;                      /* this copy is not resident: it unloads normally */
    }

    if (t[0] != WORD0 || t[1] != WORD1) {
        show_msgbox("wphome", "OS code differs from 6.2.0.333. Not patching.");
        return 1;
    }
    rc = &ctl;
    if (!load_into(rc, paths[0])) {
        show_msgbox("wphome", "Could not load the first wallpaper.");
        return 1;
    }
    HOOK_INSTALL(TARGET, wp_hook);
    show_msgbox("wphome", "Wallpaper installed. Run wphome again any time to pick another one.");
    if (nfiles > 1) menu(rc);
    nl_set_resident();
    _exit(0);
    return 0;
}
void _fini(void) {}
void _init(void) {}
