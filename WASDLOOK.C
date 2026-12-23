/*
 * WASDLOOK.C - the DOS version of WASDLOOK: patches the supported games in
 *              the current directory. The patching itself is in WLCORE.C,
 *              which also describes the games and how each one is patched.
 *
 * Copyright (c) 2026 gapf2010. MIT License, see LICENSE.
 *
 * Build with Open Watcom (16-bit tiny model .COM):
 *   wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C WLCORE.C
 */
#include <stdio.h>
#include <stdarg.h>
#include "WLCORE.H"

int wl_printf(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}

static int usage(void)
{
    printf("Run it in your game directory (Doom, Doom II, Final Doom,\n"
           "Heretic, Hexen, Strife, Rise of the Triad, Blake Stone,\n"
           "Corridor 7, Wolfenstein 3D or Spear of Destiny):\n\n"
           "  WASDLOOK      mouse only turns (and looks up/down in Heretic,\n"
           "                Hexen, Strife and Rise of the Triad). Keys are\n"
           "                not changed\n"
           "  WASDLOOK /K   same, and set the movement keys to WASD\n"
           "  WASDLOOK /U   undo everything\n\n"
           "Heretic, Hexen, Strife and Rise of the Triad only:\n\n"
           "  /S:n          up/down look speed, 1 to %d. Lower is faster,\n"
           "                the default is %d\n"
           "  /I            invert up/down look\n\n"
           "Options can be combined. If you leave out /S or /I, they go"
           " back to default.\n", SPEED_MAX, SPEED_DEFAULT);
    return 1;
}

/* Parses "/S:n" or "/Sn". Returns 0 if it is not valid. */
static int parsespeed(const char *p)
{
    int n = 0;

    if (*p == ':' || *p == '=') p++;
    if (!*p) return 0;
    for (; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
        n = n * 10 + (*p - '0');
        if (n > SPEED_MAX) return 0;
    }
    return n;
}

int main(int argc, char **argv)
{
    wlopts_t o = { 0, 0, 0, SPEED_DEFAULT };
    int i, r;

    printf("WASDLOOK " WL_VERSION " - mouse and WASD patcher for DOS Doom,"
           " Heretic, Hexen, Strife,\nRise of the Triad, Blake Stone,"
           " Corridor 7, Wolfenstein 3D and Spear of Destiny\n\n");
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if ((a[0] != '/' && a[0] != '-') || !a[1]) return usage();
        if (a[1] == 's' || a[1] == 'S') {
            o.speed = parsespeed(a + 2);
            if (!o.speed) return usage();
            continue;
        }
        if (a[2]) return usage();
        switch (a[1]) {
        case 'u': case 'U': o.undo = 1; break;
        case 'k': case 'K': o.dokeys = 1; break;
        case 'm': case 'M': break;      /* the default since 2.3 */
        case 'i': case 'I': o.invert = 1; break;
        default: return usage();
        }
    }

    r = wl_run(&o, NULL);
    if (!(r & WL_FOUND)) {
        printf("No supported game here.\n\n");
        return usage();
    }
    if ((r & WL_KEYS) && !o.undo && !o.dokeys)
        printf("\nMovement keys were not changed. Use /K to set them to"
               " WASD.\n");
    return (r & WL_BAD) ? 2 : 0;
}
