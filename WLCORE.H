/*
 * WLCORE.H - the patching engine shared by WASDLOOK (DOS) and WASDLOOKW
 *            (Windows). See WLCORE.C.
 *
 * Copyright (c) 2026 gapf2010. MIT License, see LICENSE.
 */
#ifndef WLCORE_H
#define WLCORE_H

#define WL_VERSION "3.0"

/* Look speed: mouse counts per view unit, so lower is faster. Stored as a
   single byte, and stepmul times as much (5 at most) for the stepped look,
   so the maximum is 51. In Rise of the Triad the speed is counts per two
   angle units, which is about the same as a Heretic view unit. */
#define SPEED_DEFAULT 8
#define SPEED_MAX 50

typedef struct {
    int undo;                   /* /U */
    int dokeys;                 /* /K */
    int invert;                 /* /I */
    int speed;                  /* /S:n, or SPEED_DEFAULT */
} wlopts_t;

/* wl_run patches or restores every supported game in the current
   directory, or only the one whose EXE is named ONLY (if not NULL), and
   prints what it does. It returns these flags: */
#define WL_FOUND 1              /* a supported game was there */
#define WL_KEYS  2              /* one of them supports /K */
#define WL_BAD   4              /* something went wrong */
int wl_run(const wlopts_t *o, const char *only);

/* wl_identify looks at the file NAME in the current directory. It returns
   1 and fills in INFO if it is a game version WASDLOOK knows. Otherwise it
   returns 0; INFO->exe is still set if the name is one of ours. */
#define WL_ORIGINAL 0
#define WL_MOUSE    1           /* patched */
#define WL_WASD     2           /* patched, with /K */
typedef struct {
    const char *exe;            /* the name in our tables */
    const char *title;
    int state;
    int haslook;                /* up/down look: /S and /I apply */
    int haskeys;                /* /K applies */
    int speed, invert;          /* current look settings, if patched */
} wlinfo_t;
int wl_identify(const char *name, wlinfo_t *info);

/* Supplied by the front end: prints like printf */
int wl_printf(const char *fmt, ...);

#endif
