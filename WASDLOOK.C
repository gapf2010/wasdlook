/*
 * WASDLOOK - better mouse control and optional WASD movement for DOS
 *            Doom, Doom II, Heretic and Hexen
 *
 * Patches, in the current directory:
 *   DOOM.EXE     The Ultimate Doom 1.9   (715493 bytes)
 *   DOOM2.EXE    Doom II 1.9             (709905 bytes)
 *   DOOM2.EXE    Final Doom 1.9          (722629 bytes)
 *   HERETIC.EXE  Heretic 1.3             (728031 bytes)
 *   HEXEN.EXE    Hexen 1.1               (923019 bytes)
 * and, with /K, the four movement keys in the matching .CFG file.
 *
 * What changes in the EXE:
 *   All Doom games:  "forward += mousey;" is removed, so the mouse only
 *                    turns.
 *   Heretic, Hexen:  the same, and vertical mouse motion looks up and
 *                    down instead. See HOOKS.ASM.
 *   All, with /K:    the built-in default movement keys become WASD. The
 *                    games only use these when there is no .CFG file.
 *
 * Copyright (c) 2026 gapf2010. MIT License, see LICENSE.
 *
 * Build with Open Watcom (16-bit tiny model .COM):
 *   wcl -cc -0 -os -wx -mt -bcl=com WASDLOOK.C
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NKEYS 4
#define MAXPATCH 9

typedef unsigned char byte;

typedef struct {
    long ofs;                   /* file offset */
    byte len;
    byte before[MAXPATCH];
    byte after[MAXPATCH];
} patch_t;

#include "HOOKS.H"

/* ADD EBP,EAX becomes two NOPs. The bytes after it are only there to
   check that this is the right place. */
static const patch_t doom_patch[] = {
    { 401817L, 9,
      { 0x01, 0xC5, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B },
      { 0x90, 0x90, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B } } };
static const patch_t doom2_patch[] = {
    { 401273L, 9,
      { 0x01, 0xC5, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B },
      { 0x90, 0x90, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B } } };

static const patch_t final_patch[] = {
    { 404089L, 9,
      { 0x01, 0xC5, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B },
      { 0x90, 0x90, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B } } };

/* Scancodes, as stored in the .CFG and in the EXE's defaults table */
static const char *keyname[NKEYS] =
    { "key_up", "key_down", "key_strafeleft", "key_straferight" };
static const int keystock[NKEYS] = { 72, 80, 51, 52 };  /* Up Down , . */
static const int keywasd[NKEYS]  = { 17, 31, 30, 32 };  /* W  S    A D */

typedef struct {
    const char *title;
    const char *exe, *exebak;
    const char *cfg, *cfgbak;
    long size;
    const patch_t *patch;
    int npatches;
    long key[NKEYS];            /* file offsets of the default keys */
    const byte *code;           /* code added in unused space, or NULL */
    unsigned codelen;
    long codeofs;
    int smooth, step;           /* offsets of the speed divisors in code */
} game_t;

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define INVERT 15               /* offset of the invert flag in the code */

/* Look speed: mouse counts per view unit, so lower is faster. Stored as a
   single byte, and five times as much for the stepped look, so the
   maximum is 51. */
#define SPEED_DEFAULT 8
#define SPEED_MAX 50

/* Games that share an EXE name must be next to each other. They are told
   apart by size. */
static const game_t games[] = {
    { "The Ultimate Doom 1.9",
      "DOOM.EXE", "DOOM.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      715493L, doom_patch, COUNT(doom_patch),
      { 637388L, 637408L, 637428L, 637448L }, NULL, 0, 0L, 0, 0 },
    { "Doom II 1.9",
      "DOOM2.EXE", "DOOM2.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      709905L, doom2_patch, COUNT(doom2_patch),
      { 632760L, 632780L, 632800L, 632820L }, NULL, 0, 0L, 0, 0 },
    { "Final Doom 1.9 (TNT: Evilution / The Plutonia Experiment)",
      "DOOM2.EXE", "DOOM2.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      722629L, final_patch, COUNT(final_patch),
      { 638972L, 638992L, 639012L, 639032L }, NULL, 0, 0L, 0, 0 },
    { "Heretic 1.3",
      "HERETIC.EXE", "HERETIC.ORG", "HERETIC.CFG", "HERCFG.ORG",
      728031L, heretic_patch, COUNT(heretic_patch),
      { 634660L, 634680L, 634700L, 634720L },
      heretic_code, sizeof(heretic_code), HERETIC_CAVE,
      HERETIC_SMOOTH, HERETIC_STEP },
    { "Hexen 1.1",
      "HEXEN.EXE", "HEXEN.ORG", "HEXEN.CFG", "HEXCFG.ORG",
      923019L, hexen_patch, COUNT(hexen_patch),
      { 825292L, 825312L, 825332L, 825352L },
      hexen_code, sizeof(hexen_code), HEXEN_CAVE,
      HEXEN_SMOOTH, HEXEN_STEP }
};

static byte copybuf[4096];

/* ------------------------------------------------------------------ */

static int readat(FILE *f, long ofs, byte *p, unsigned n)
{
    return fseek(f, ofs, SEEK_SET) == 0 && fread(p, 1, n, f) == n;
}

static int writeat(FILE *f, long ofs, const byte *p, unsigned n)
{
    return fseek(f, ofs, SEEK_SET) == 0 && fwrite(p, 1, n, f) == n;
}

static int exists(const char *name)
{
    FILE *f = fopen(name, "rb");
    if (f) fclose(f);
    return f != NULL;
}

static int copyfile(const char *from, const char *to)
{
    FILE *in, *out;
    unsigned n;
    int ok = 1;

    in = fopen(from, "rb");
    if (!in) return 0;
    out = fopen(to, "wb");
    if (!out) { fclose(in); return 0; }
    while (ok && (n = fread(copybuf, 1, sizeof(copybuf), in)) != 0)
        if (fwrite(copybuf, 1, n, out) != n) ok = 0;
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out)) ok = 0;
    if (!ok) remove(to);
    return ok;
}

typedef struct {
    int patched;
    int invert, speed;          /* both 0 if the game has no up/down look */
    int wasd;                   /* built-in default keys are WASD */
} state_t;

static int same(const state_t *a, const state_t *b)
{
    return a->patched == b->patched && a->invert == b->invert
        && a->speed == b->speed && a->wasd == b->wasd;
}

/* The added code, with the options filled in. */
static void makecode(const game_t *g, const state_t *st, byte *code)
{
    memcpy(code, g->code, g->codelen);
    code[INVERT] = (byte)st->invert;
    code[g->smooth] = (byte)st->speed;
    code[g->step] = (byte)(st->speed * 5);
}

static byte code[512], want[512];

/* Reads the current state of the mouse code and the default keys.
   Returns 0 if any byte is not what we expect. */
static int getstate(FILE *f, const game_t *g, state_t *st)
{
    byte b[MAXPATCH];
    int i, v, n = 0;
    unsigned u;

    for (i = 0; i < g->npatches; i++) {
        const patch_t *p = &g->patch[i];
        if (!readat(f, p->ofs, b, p->len)) return 0;
        if (!memcmp(b, p->after, p->len)) n++;
        else if (memcmp(b, p->before, p->len)) return 0;
    }
    if (n != 0 && n != g->npatches) return 0;
    st->patched = (n != 0);
    st->invert = st->speed = 0;

    if (g->code) {
        if (g->codelen > sizeof(code) ||
            !readat(f, g->codeofs, code, g->codelen)) return 0;
        if (n) {
            st->invert = code[INVERT];
            st->speed = code[g->smooth];
            if (st->invert > 1 || st->speed < 1 || st->speed > SPEED_MAX)
                return 0;
            makecode(g, st, want);
            if (memcmp(code, want, g->codelen)) return 0;
        } else {
            for (u = 0; u < g->codelen; u++)
                if (code[u]) return 0;
        }
    }

    for (i = n = 0; i < NKEYS; i++) {
        if (!readat(f, g->key[i], b, 4)) return 0;
        if (b[1] || b[2] || b[3]) return 0;
        v = b[0];
        if (v == keywasd[i]) n++;
        else if (v != keystock[i]) return 0;
    }
    if (n != 0 && n != NKEYS) return 0;
    st->wasd = (n == NKEYS);
    return 1;
}

static int setstate(FILE *f, const game_t *g, const state_t *st)
{
    int i, ok = 1;
    byte b;

    if (g->code) {
        memset(code, 0, sizeof(code));
        if (st->patched) makecode(g, st, code);
        if (!writeat(f, g->codeofs, code, g->codelen)) ok = 0;
    }
    for (i = 0; i < g->npatches; i++) {
        const patch_t *p = &g->patch[i];
        if (!writeat(f, p->ofs, st->patched ? p->after : p->before,
                     p->len))
            ok = 0;
    }
    for (i = 0; i < NKEYS; i++) {
        b = (byte)(st->wasd ? keywasd[i] : keystock[i]);
        if (!writeat(f, g->key[i], &b, 1)) ok = 0;
    }
    return ok;
}

static void showlook(const state_t *st)
{
    if (st->speed)
        printf("  Up/down look: speed %d%s%s.\n", st->speed,
               st->speed == SPEED_DEFAULT ? " (default)" : "",
               st->invert ? ", inverted" : "");
}

/* Set by doexe: the EXE had WASD as built-in keys, so /K was used on it. */
static int hadwasd;

/* G is the first game with this EXE name. Returns 1 if fine, 0 if not
   found, -1 on any problem. */
static int doexe(const game_t *g, int undo, int dokeys, int invert,
                 int speed)
{
    FILE *f;
    long size;
    int ok;
    state_t cur, goal;

    f = fopen(g->exe, "rb");
    if (!f) return 0;
    fseek(f, 0L, SEEK_END);
    size = ftell(f);
    while (size != g->size && g + 1 < games + COUNT(games)
           && !strcmp(g[1].exe, g->exe)) g++;
    if (size != g->size || !getstate(f, g, &cur)) {
        fclose(f);
        printf("%s: not a version I know. Not changed.\n", g->exe);
        return -1;
    }
    fclose(f);
    printf("%s: %s\n", g->exe, g->title);

    hadwasd = cur.wasd;
    goal.patched = !undo;
    goal.invert = (!undo && g->code) ? invert : 0;
    goal.speed = (!undo && g->code) ? speed : 0;
    goal.wasd = undo ? 0 : (dokeys ? 1 : cur.wasd);
    if (same(&cur, &goal)) {
        printf("  Already %s.\n", undo ? "original" : "patched");
        showlook(&goal);
        return 1;
    }

    if (!undo && !cur.patched && !cur.wasd && !exists(g->exebak)) {
        if (!copyfile(g->exe, g->exebak)) {
            printf("  Cannot write backup %s (disk full?). Not changed.\n",
                   g->exebak);
            return -1;
        }
        printf("  Backup saved as %s\n", g->exebak);
    }

    f = fopen(g->exe, "r+b");
    if (!f) {
        printf("  Cannot write to it. Try: ATTRIB -R %s\n", g->exe);
        return -1;
    }
    ok = setstate(f, g, &goal);
    if (fclose(f)) ok = 0;

    /* Read it back */
    f = ok ? fopen(g->exe, "rb") : NULL;
    if (!f || !getstate(f, g, &cur) || !same(&cur, &goal)) ok = 0;
    if (f) fclose(f);
    if (!ok) {
        printf("  WRITE ERROR! Restore it with: COPY %s %s\n",
               g->exebak, g->exe);
        return -1;
    }
    printf(undo ? "  Restored to original.\n" : "  Patched.\n");
    showlook(&goal);
    return 1;
}

/* ------------------------------------------------------------------ */

/* If the line sets one of our keys, returns its index, else -1. */
static int parsekey(const char *line, int *value)
{
    char word[32];
    int i;

    if (sscanf(line, "%31s %d", word, value) != 2) return -1;
    for (i = 0; i < NKEYS; i++)
        if (!strcmp(word, keyname[i])) return i;
    return -1;
}

static char line[256];

/* Reads the four keys; -1 where a key is missing. Returns 0 if no file. */
static int readkeys(const char *name, int *val)
{
    FILE *f;
    int i, v, start = 1;

    for (i = 0; i < NKEYS; i++) val[i] = -1;
    f = fopen(name, "r");
    if (!f) return 0;
    while (fgets(line, sizeof(line), f)) {
        if (start && (i = parsekey(line, &v)) >= 0) val[i] = v;
        start = strchr(line, '\n') != NULL;
    }
    fclose(f);
    return 1;
}

static int docfg(const char *cfg, const char *bak, int undo)
{
    static const char tmp[] = "WASDLOOK.$$$";
    FILE *in, *out;
    int cur[NKEYS], want[NKEYS], old[NKEYS];
    int i, v, start = 1, change = 0, ok = 1;

    if (!readkeys(cfg, cur)) {
        if (!undo)
            printf("%s: not found. If you run SETUP later, run"
                   " WASDLOOK again.\n", cfg);
        return 1;
    }
    readkeys(bak, old);
    for (i = 0; i < NKEYS; i++) {
        if (!undo) want[i] = keywasd[i];
        else if (cur[i] != keywasd[i]) want[i] = cur[i];  /* user's own */
        else if (old[i] >= 0 && old[i] != keywasd[i]) want[i] = old[i];
        else want[i] = keystock[i];
        if (cur[i] != want[i]) change = 1;
    }
    if (!change) {
        printf("%s: no change needed.\n", cfg);
        return 1;
    }
    if (!undo && !copyfile(cfg, bak)) {
        printf("%s: cannot write backup. Not changed.\n", cfg);
        return -1;
    }

    in = fopen(cfg, "r");
    out = in ? fopen(tmp, "w") : NULL;
    if (!out) {
        if (in) fclose(in);
        printf("%s: cannot write. Not changed.\n", cfg);
        return -1;
    }
    while (fgets(line, sizeof(line), in)) {
        i = start ? parsekey(line, &v) : -1;
        start = strchr(line, '\n') != NULL;
        if (i >= 0) {
            if (fprintf(out, "%s\t\t%d\n", keyname[i], want[i]) < 0) ok = 0;
        } else if (fputs(line, out) == EOF) ok = 0;
    }
    if (!start) fputc('\n', out);
    if (!undo)                          /* add keys that were missing */
        for (i = 0; i < NKEYS; i++)
            if (cur[i] < 0 &&
                fprintf(out, "%s\t\t%d\n", keyname[i], want[i]) < 0) ok = 0;
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out)) ok = 0;
    if (!ok || remove(cfg)) {
        remove(tmp);
        printf("%s: cannot write. Not changed.\n", cfg);
        return -1;
    }
    if (rename(tmp, cfg)) {
        printf("%s: rename failed. Your settings are in %s\n", cfg, tmp);
        return -1;
    }
    if (undo) printf("%s: previous keys restored.\n", cfg);
    else printf("%s: movement set to WASD (old one is %s).\n", cfg, bak);
    return 1;
}

static int usage(void)
{
    printf("Run it in your game directory (Doom, Doom II, Final Doom,\n"
           "Heretic or Hexen):\n\n"
           "  WASDLOOK      mouse only turns (and looks up/down in\n"
           "                Heretic and Hexen). Keys are not changed\n"
           "  WASDLOOK /K   same, and set the movement keys to WASD\n"
           "  WASDLOOK /U   undo everything\n\n"
           "Heretic and Hexen only:\n\n"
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
    int undo = 0, dokeys = 0, invert = 0, speed = SPEED_DEFAULT;
    int found = 0, bad = 0, i, r;
    const char *lastcfg = "";

    printf("WASDLOOK 2.3 - mouse and WASD patcher for DOS Doom, Heretic"
           " and Hexen\n\n");
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if ((a[0] != '/' && a[0] != '-') || !a[1]) return usage();
        if (a[1] == 's' || a[1] == 'S') {
            speed = parsespeed(a + 2);
            if (!speed) return usage();
            continue;
        }
        if (a[2]) return usage();
        switch (a[1]) {
        case 'u': case 'U': undo = 1; break;
        case 'k': case 'K': dokeys = 1; break;
        case 'm': case 'M': break;      /* the default since 2.3 */
        case 'i': case 'I': invert = 1; break;
        default: return usage();
        }
    }

    for (i = 0; i < COUNT(games); i++) {
        const game_t *g = &games[i];
        if (i && !strcmp(g->exe, g[-1].exe)) continue;
        r = doexe(g, undo, dokeys, invert, speed);
        if (r) found = 1;
        if (r < 0) bad = 1;
        if (r > 0 && (undo ? hadwasd : dokeys) && strcmp(lastcfg, g->cfg)) {
            lastcfg = g->cfg;
            if (docfg(g->cfg, g->cfgbak, undo) < 0) bad = 1;
        }
    }
    if (!found) {
        printf("No DOOM.EXE, DOOM2.EXE, HERETIC.EXE or HEXEN.EXE here.\n\n");
        return usage();
    }
    if (!undo && !dokeys)
        printf("\nMovement keys were not changed. Use /K to set them to"
               " WASD.\n");
    return bad ? 2 : 0;
}
