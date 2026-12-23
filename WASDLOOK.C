/*
 * WASDLOOK - better mouse control and optional WASD movement for DOS
 *            Doom, Doom II, Heretic, Hexen, Strife, Rise of the Triad,
 *            Blake Stone, Corridor 7, Wolfenstein 3D and Spear of Destiny
 *
 * Patches, in the current directory:
 *   DOOM.EXE     The Ultimate Doom 1.9   (715493 bytes)
 *   DOOM2.EXE    Doom II 1.9             (709905 bytes)
 *   DOOM2.EXE    Final Doom 1.9          (722629 bytes)
 *   HERETIC.EXE  Heretic 1.3             (728031 bytes)
 *   HEXEN.EXE    Hexen 1.1               (923019 bytes)
 *   ROTT.EXE     Rise of the Triad 1.3: original DOS release, GOG
 *   STRIFE1.EXE  Strife 1.2 and 1.31
 *   BS_AOG.EXE   Blake Stone: Aliens of Gold 2.1 and 3.0
 *   BS_FIRE.EXE  Blake Stone: Planet Strike 1.01
 *   CORR7CD.EXE  Corridor 7: Alien Invasion, CD version
 *   WOLF3D.EXE   Wolfenstein 3D 1.4: id Software release, Apogee 1.4g, GOG
 *   SPEAR.EXE    Spear of Destiny: original DOS release, GOG
 * and, with /K, the movement keys in the matching config file.
 *
 * What changes in the EXE:
 *   All Doom games:  "forward += mousey;" is removed, so the mouse only
 *                    turns.
 *   Heretic, Hexen:  the same, and vertical mouse motion looks up and
 *                    down instead. See HOOKS.ASM.
 *   Rise of the Triad: the same as Heretic. See ROTT.ASM. /K also moves
 *                    Aim from A to X, and Use to E.
 *   Strife:          the same as Heretic. See STRIFE.ASM. /K also moves
 *                    Jump to Space, Use to E and Mission to M.
 *   Blake Stone:     the same as Doom, and with /K strafing keys. Its EXE
 *                    is packed with LZEXE, so it is unpacked first. See the
 *                    Blake Stone section and BLAKE.ASM.
 *   Corridor 7:      the same as Blake Stone, not packed. See CORR7.ASM.
 *   Wolfenstein 3D:  the same as Blake Stone; the Apogee and GOG EXEs are
 *                    packed, the id Software one is not. See WOLF3D.ASM.
 *   Spear of Destiny: the same as Wolfenstein 3D; both EXEs are packed.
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

#define MAXKEYS 8
#define MAXPATCH 12

typedef unsigned char byte;

typedef struct {
    long ofs;                   /* file offset */
    byte len;
    byte before[MAXPATCH];
    byte after[MAXPATCH];
} patch_t;

typedef struct {
    long ofs;                   /* file offset */
    unsigned len;
    const byte *orig, *mouse, *wasd;    /* mouse NULL: same as orig */
} bsite_t;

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

/* The keys /K sets: their names in the text config file, and their
   scancodes, as stored there and in the EXE's defaults table. */
typedef struct {
    int n;
    const char *name[MAXKEYS];
    int stock[MAXKEYS], wasd[MAXKEYS];
    const char *format;         /* how a line of the config file is written */
    const char *note;           /* printed when /K sets the keys, or NULL */
} keyset_t;

static const keyset_t doomkeys = {
    4, { "key_up", "key_down", "key_strafeleft", "key_straferight" },
    { 72, 80, 51, 52 },                 /* Up Down , . */
    { 17, 31, 30, 32 },                 /* W  S    A D */
    "%s\t\t%d\n", NULL
};

/* Strife's Jump key is on A and its Mission key on W. Jump moves to
   Space, which Use leaves for E, and Mission to M. */
static const keyset_t strifekeys = {
    7, { "key_up", "key_down", "key_strafeleft", "key_straferight",
         "key_jump", "key_mission", "key_use" },
    { 72, 80, 51, 52, 30, 17, 57 },     /* Up Down , . A W Space */
    { 17, 31, 30, 32, 57, 50, 18 },     /* W  S    A D Space M E */
    "%s\t\t%d\n", "Jump is now on Space, Use on E and Mission on M."
};

/* Rise of the Triad's Aim key is on A, so it moves to X. Use moves from
   Space to E. */
static const keyset_t rottkeys = {
    6, { "Forward", "Backward", "StrafeLeft", "StrafeRight", "Aim", "Use" },
    { 72, 80, 51, 52, 30, 57 },         /* Up Down , . A Space */
    { 17, 31, 30, 32, 45, 18 },         /* W  S    A D X E */
    "%-19s%d\n", "Aim is now on X and Use on E."
};

/* The config file keys that /K changes. Blake Stone's CONFIG.BS6 and
   CONFIG.VSI keep the four movement keys as words at offset 696: forward,
   right, back, left. Then come the button keys: attack, strafe, run,
   use... The game's controls menu does not accept Q, W or E, so /K sets
   the use key here. Corridor 7's CONFIG.DAT has the same layout at offset
   212; its 14th button is on S, which /K moves to Z. Wolfenstein 3D's
   CONFIG.WL6 and Spear of Destiny's CONFIG.SOD have the movement keys at
   offset 478. */

typedef struct {
    long ofs;
    unsigned len;
    const char *what, *stockname, *wasdname;
    byte stock[8], wasd[8];
} bscfg_t;

static const bscfg_t bscfg[] = {
    { 696L, 8, "movement keys", "the arrows", "WASD",
      { 72, 0, 77, 0, 80, 0, 75, 0 }, { 17, 0, 32, 0, 31, 0, 30, 0 } },
    { 710L, 2, "use key", "Space", "E", { 57, 0 }, { 18, 0 } }
};

static const bscfg_t w3cfg[] = {
    { 478L, 8, "movement keys", "the arrows", "WASD",
      { 72, 0, 77, 0, 80, 0, 75, 0 }, { 17, 0, 32, 0, 31, 0, 30, 0 } }
};

static const bscfg_t c7cfg[] = {
    { 212L, 8, "movement keys", "the arrows", "WASD",
      { 72, 0, 77, 0, 80, 0, 75, 0 }, { 17, 0, 32, 0, 31, 0, 30, 0 } },
    { 246L, 2, "S key's action", "S", "Z", { 31, 0 }, { 44, 0 } }
};

typedef struct {
    const char *title;
    const char *exe, *exebak;
    const char *cfg, *cfgbak;
    long size;
    const patch_t *patch;
    int npatches;
    const keyset_t *keys;
    long key[MAXKEYS];          /* file offsets of the default keys */
    const byte *code;           /* code added in unused space, or NULL */
    unsigned codelen;
    long codeofs;
    int smooth, step;           /* offsets of the speed divisors in code */
    int stepmul;                /* step divisor = speed * stepmul */
} game_t;

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define INVERT 15               /* offset of the invert flag in the code */

/* Look speed: mouse counts per view unit, so lower is faster. Stored as a
   single byte, and stepmul times as much (5 at most) for the stepped look,
   so the maximum is 51. In Rise of the Triad the speed is counts per two
   angle units, which is about the same as a Heretic view unit. */
#define SPEED_DEFAULT 8
#define SPEED_MAX 50

/* Games that share an EXE name must be next to each other. They are told
   apart by size. */
static const game_t games[] = {
    { "The Ultimate Doom 1.9",
      "DOOM.EXE", "DOOM.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      715493L, doom_patch, COUNT(doom_patch), &doomkeys,
      { 637388L, 637408L, 637428L, 637448L }, NULL, 0, 0L, 0, 0, 0 },
    { "Doom II 1.9",
      "DOOM2.EXE", "DOOM2.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      709905L, doom2_patch, COUNT(doom2_patch), &doomkeys,
      { 632760L, 632780L, 632800L, 632820L }, NULL, 0, 0L, 0, 0, 0 },
    { "Final Doom 1.9 (TNT: Evilution / The Plutonia Experiment)",
      "DOOM2.EXE", "DOOM2.ORG", "DEFAULT.CFG", "DEFAULT.ORG",
      722629L, final_patch, COUNT(final_patch), &doomkeys,
      { 638972L, 638992L, 639012L, 639032L }, NULL, 0, 0L, 0, 0, 0 },
    { "Heretic 1.3",
      "HERETIC.EXE", "HERETIC.ORG", "HERETIC.CFG", "HERCFG.ORG",
      728031L, heretic_patch, COUNT(heretic_patch), &doomkeys,
      { 634660L, 634680L, 634700L, 634720L },
      heretic_code, sizeof(heretic_code), HERETIC_CAVE,
      HERETIC_SMOOTH, HERETIC_STEP, 5 },
    { "Hexen 1.1",
      "HEXEN.EXE", "HEXEN.ORG", "HEXEN.CFG", "HEXCFG.ORG",
      923019L, hexen_patch, COUNT(hexen_patch), &doomkeys,
      { 825292L, 825312L, 825332L, 825352L },
      hexen_code, sizeof(hexen_code), HEXEN_CAVE,
      HEXEN_SMOOTH, HEXEN_STEP, 5 },
    /* The default keys are a table of 4-byte scancodes in the order of
       CONFIG.ROT: Use is entry 3, StrafeLeft 16, StrafeRight 17, Aim 19,
       Forward 20, Backward 22. */
    { "Rise of the Triad 1.3 (original DOS release)",
      "ROTT.EXE", "ROTT.ORG", "CONFIG.ROT", "ROTTCFG.ORG",
      1151345L, rottdos_patch, COUNT(rottdos_patch), &rottkeys,
      { 0x10a2f4L + 80, 0x10a2f4L + 88, 0x10a2f4L + 64, 0x10a2f4L + 68,
        0x10a2f4L + 76, 0x10a2f4L + 12 },
      rottdos_code, sizeof(rottdos_code), ROTTDOS_CAVE,
      ROTTDOS_SMOOTH, ROTTDOS_STEP, 2 },
    { "Rise of the Triad 1.3 (GOG release)",
      "ROTT.EXE", "ROTT.ORG", "CONFIG.ROT", "ROTTCFG.ORG",
      1150433L, rottgog_patch, COUNT(rottgog_patch), &rottkeys,
      { 0x109f84L + 80, 0x109f84L + 88, 0x109f84L + 64, 0x109f84L + 68,
        0x109f84L + 76, 0x109f84L + 12 },
      rottgog_code, sizeof(rottgog_code), ROTTGOG_CAVE,
      ROTTGOG_SMOOTH, ROTTGOG_STEP, 2 },
    { "Strife 1.2",
      "STRIFE1.EXE", "STRIFE1.ORG", "STRIFE.CFG", "STRIFCFG.ORG",
      752691L, strife12_patch, COUNT(strife12_patch), &strifekeys,
      { 0xa3584L, 0xa3598L, 0xa35acL, 0xa35c0L, 0xa35e8L, 0xa3610L,
        0xa3700L },
      strife12_code, sizeof(strife12_code), STRIFE12_CAVE,
      STRIFE12_SMOOTH, STRIFE12_STEP, 5 },
    { "Strife 1.31",
      "STRIFE1.EXE", "STRIFE1.ORG", "STRIFE.CFG", "STRIFCFG.ORG",
      753215L, strife131_patch, COUNT(strife131_patch), &strifekeys,
      { 0xa3790L, 0xa37a4L, 0xa37b8L, 0xa37ccL, 0xa37f4L, 0xa381cL,
        0xa390cL },
      strife131_code, sizeof(strife131_code), STRIFE131_CAVE,
      STRIFE131_SMOOTH, STRIFE131_STEP, 5 }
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
    code[g->step] = (byte)(st->speed * g->stepmul);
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

    for (i = n = 0; i < g->keys->n; i++) {
        if (!readat(f, g->key[i], b, 4)) return 0;
        if (b[1] || b[2] || b[3]) return 0;
        v = b[0];
        if (v == g->keys->wasd[i]) n++;
        else if (v != g->keys->stock[i]) return 0;
    }
    if (n != 0 && n != g->keys->n) return 0;
    st->wasd = (n == g->keys->n);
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
    for (i = 0; i < g->keys->n; i++) {
        b = (byte)(st->wasd ? g->keys->wasd[i] : g->keys->stock[i]);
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
static int parsekey(const keyset_t *k, const char *line, int *value)
{
    char word[32];
    int i;

    if (sscanf(line, "%31s %d", word, value) != 2) return -1;
    for (i = 0; i < k->n; i++)
        if (!strcmp(word, k->name[i])) return i;
    return -1;
}

static char line[256];

/* Reads our keys; -1 where a key is missing. Returns 0 if no file. */
static int readkeys(const keyset_t *k, const char *name, int *val)
{
    FILE *f;
    int i, v, start = 1;

    for (i = 0; i < k->n; i++) val[i] = -1;
    f = fopen(name, "r");
    if (!f) return 0;
    while (fgets(line, sizeof(line), f)) {
        if (start && (i = parsekey(k, line, &v)) >= 0) val[i] = v;
        start = strchr(line, '\n') != NULL;
    }
    fclose(f);
    return 1;
}

/* With /K the old file is kept as the backup. /U puts back the keys from
   the backup, but leaves any key that is no longer what /K set. Without a
   backup, /K changed nothing (the keys were already set), so /U leaves
   them too. */
static int docfg(const keyset_t *k, const char *cfg, const char *bak,
                 int undo)
{
    static const char tmp[] = "WASDLOOK.$$$";
    FILE *in, *out;
    int cur[MAXKEYS], want[MAXKEYS], old[MAXKEYS];
    int i, v, start = 1, change = 0, ok = 1, hasbak;

    if (!readkeys(k, cfg, cur)) {
        if (!undo)
            printf("%s: not found. If you run SETUP later, run"
                   " WASDLOOK again.\n", cfg);
        return 1;
    }
    hasbak = readkeys(k, bak, old);
    for (i = 0; i < k->n; i++) {
        if (!undo) want[i] = k->wasd[i];
        else if (cur[i] != k->wasd[i] || !hasbak) want[i] = cur[i];
        else if (old[i] >= 0) want[i] = old[i];
        else want[i] = k->stock[i];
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
        i = start ? parsekey(k, line, &v) : -1;
        start = strchr(line, '\n') != NULL;
        if (i >= 0) {
            if (fprintf(out, k->format, k->name[i], want[i]) < 0) ok = 0;
        } else if (fputs(line, out) == EOF) ok = 0;
    }
    for (i = 0; i < k->n; i++)          /* add keys that were missing */
        if (!undo && cur[i] < 0) {
            if (!start) fputc('\n', out);
            start = 1;
            if (fprintf(out, k->format, k->name[i], want[i]) < 0) ok = 0;
        }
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
    else {
        printf("%s: movement set to WASD (old one is %s).\n", cfg, bak);
        if (k->note) printf("  %s\n", k->note);
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Blake Stone                                                         */
/* ------------------------------------------------------------------ */

/* BS_AOG.EXE is packed with LZEXE 0.91. Patching it means unpacking it
   into a normal EXE, which runs the same, and changing that. The file is
   recognised by its size and CRC-32: the packed original as a whole, the
   unpacked one with every patch site counted as original. The bytes at
   the sites then tell which of these it is:
     unpacked   not patched (after /U without the backup)
     mouse      PollMouseMove no longer adds to controly
     wasd       also /K: see BLAKE.ASM, and the default keys are WASD */

typedef struct {
    const char *title;
    const char *exe, *bak, *cfg;    /* cfg NULL: no /K yet */
    const bscfg_t *keys;
    int nkeys;
    long packsize, unpsize;         /* packsize 0: the EXE is not packed */
    unsigned long packcrc, unpcrc;
    const bsite_t *site;
    int nsites;
} blake_t;

static const blake_t blakes[] = {
    { "Blake Stone: Aliens of Gold 3.0",
      "BS_AOG.EXE", "BS_AOG.ORG", "CONFIG.BS6",
      bscfg, COUNT(bscfg),
      139809L, 346224L, 0x7C401197UL, 0x654632DDUL,
      blake30_site, COUNT(blake30_site) },
    { "Blake Stone: Aliens of Gold 2.1",
      "BS_AOG.EXE", "BS_AOG.ORG", "CONFIG.BS6",
      bscfg, COUNT(bscfg),
      139809L, 346176L, 0x23DA7B5AUL, 0xF4E26940UL,
      blakegog_site, COUNT(blakegog_site) },
    { "Blake Stone: Planet Strike 1.01",
      "BS_FIRE.EXE", "BS_FIRE.ORG", "CONFIG.VSI",
      bscfg, COUNT(bscfg),
      144390L, 355408L, 0xF8293A7FUL, 0x415BA3F2UL,
      blakeps_site, COUNT(blakeps_site) },
    { "Corridor 7: Alien Invasion (CD version)",
      "CORR7CD.EXE", "CORR7CD.ORG", "CONFIG.DAT",
      c7cfg, COUNT(c7cfg),
      0L, 250776L, 0UL, 0x5B316170UL,
      corr7_site, COUNT(corr7_site) },
    { "Wolfenstein 3D 1.4 (id Software release)",
      "WOLF3D.EXE", "WOLF3D.ORG", "CONFIG.WL6",
      w3cfg, COUNT(w3cfg),
      0L, 259310L, 0UL, 0xDED9FF6FUL,
      wolfid_site, COUNT(wolfid_site) },
    { "Wolfenstein 3D 1.4g (Apogee)",
      "WOLF3D.EXE", "WOLF3D.ORG", "CONFIG.WL6",
      w3cfg, COUNT(w3cfg),
      110715L, 297968L, 0xFBE11EB3UL, 0xE527C0EAUL,
      wolfap_site, COUNT(wolfap_site) },
    { "Wolfenstein 3D 1.4 (GOG release)",
      "WOLF3D.EXE", "WOLF3D.ORG", "CONFIG.WL6",
      w3cfg, COUNT(w3cfg),
      108779L, 263230L, 0x6D818DBEUL, 0xD2BB5619UL,
      wolfgog_site, COUNT(wolfgog_site) },
    { "Spear of Destiny (original DOS release)",
      "SPEAR.EXE", "SPEAR.ORG", "CONFIG.SOD",
      w3cfg, COUNT(w3cfg),
      112835L, 255646L, 0xF8DD4A07UL, 0x65F446CFUL,
      soddos_site, COUNT(soddos_site) },
    { "Spear of Destiny (GOG release)",
      "SPEAR.EXE", "SPEAR.ORG", "CONFIG.SOD",
      w3cfg, COUNT(w3cfg),
      113418L, 266110L, 0x4D38A060UL, 0xAA779261UL,
      sodgog_site, COUNT(sodgog_site) }
};

/* The game being patched: set from blakes[] before calling doblake */
static const char *blakeexe, *blakebak, *bscfgname;
static const bscfg_t *curkeys;  /* and its config file keys */
static int ncurkeys;
static int blakekeys;           /* set by doblake: the game supports /K */
static const char tmpexe[] = "WASDLOOK.$$$";

static unsigned long crctab[256];

static void makecrctab(void)
{
    unsigned long c;
    int i, k;

    for (i = 0; i < 256; i++) {
        c = i;
        for (k = 0; k < 8; k++)
            c = (c & 1) ? (c >> 1) ^ 0xEDB88320UL : c >> 1;
        crctab[i] = c;
    }
}

/* Size and CRC-32 of a file. If b is given, the bytes at its patch
   sites are counted as their originals. Returns 0 if it cannot be read. */
static int crcfile(const char *name, const blake_t *b, long *size,
                   unsigned long *crc)
{
    long from, to;
    int s;
    FILE *f;
    unsigned long c = 0xFFFFFFFFUL;
    unsigned n, i;
    long total = 0;
    int ok;

    if (!crctab[1]) makecrctab();
    f = fopen(name, "rb");
    if (!f) return 0;
    while ((n = fread(copybuf, 1, sizeof(copybuf), f)) != 0) {
        for (s = 0; b && s < b->nsites; s++) {
            const bsite_t *p = &b->site[s];
            from = p->ofs > total ? p->ofs : total;
            to = p->ofs + p->len < total + n ? p->ofs + p->len : total + n;
            for (; from < to; from++)
                copybuf[(unsigned)(from - total)] =
                    p->orig[(unsigned)(from - p->ofs)];
        }
        for (i = 0; i < n; i++)
            c = crctab[(byte)c ^ copybuf[i]] ^ (c >> 8);
        total += n;
    }
    ok = !ferror(f);
    fclose(f);
    *size = total;
    *crc = c ^ 0xFFFFFFFFUL;
    return ok;
}

/* --- LZEXE 0.91 unpacker ------------------------------------------- */

static FILE *lzin, *lzout;
static byte inbuf[2048], outbuf[2048];
static unsigned inpos, inlen, outlen;
static byte ring[8192];             /* the last 8 KB of output */
static unsigned ringpos;
static long outtotal;
static int lzerr;
static unsigned bitbuf, bitcount;

static int getb(void)
{
    if (inpos == inlen) {
        inlen = fread(inbuf, 1, sizeof(inbuf), lzin);
        inpos = 0;
        if (!inlen) { lzerr = 1; return 0; }
    }
    return inbuf[inpos++];
}

static unsigned getw(void)
{
    unsigned lo = getb();
    return lo | ((unsigned)getb() << 8);
}

static void flushout(void)
{
    if (outlen && fwrite(outbuf, 1, outlen, lzout) != outlen) lzerr = 1;
    outlen = 0;
}

static void putb(byte b)
{
    ring[ringpos++ & 8191] = b;
    outbuf[outlen++] = b;
    if (outlen == sizeof(outbuf)) flushout();
    outtotal++;
}

static int getbit(void)
{
    int b = bitbuf & 1;
    if (--bitcount == 0) { bitbuf = getw(); bitcount = 16; }
    else bitbuf >>= 1;
    return b;
}

/* Reads the relocation table at the current input position. With
   write set, writes it out; returns the number of entries, or -1. */
static long relocs(int write)
{
    unsigned seg = 0, ofs = 0, span;
    long n = 0;
    byte r[4];

    for (;;) {
        span = getb();
        if (!span) {
            span = getw();
            if (!span) { seg += 0x0FFF; continue; }
            if (span == 1) break;
        }
        if (lzerr || n > 16000L) return -1;
        ofs += span;
        seg += ofs >> 4;
        ofs &= 15;
        if (write) {
            r[0] = (byte)ofs; r[1] = 0;
            r[2] = (byte)seg; r[3] = (byte)(seg >> 8);
            if (fwrite(r, 1, 4, lzout) != 4) return -1;
        }
        n++;
    }
    return n;
}

static void startin(long ofs)
{
    fseek(lzin, ofs, SEEK_SET);
    inpos = inlen = 0;
}

/* Unpacks an LZEXE 0.91 file into a normal EXE. Returns 1 if fine. */
static int unlzexe(const char *from, const char *to)
{
    unsigned h[14], info[4], nh, span, n, i;
    long stub, nrel, total, oldload, mem, minalloc;
    byte *hb = (byte *)h;

    lzerr = 0;
    lzin = fopen(from, "rb");
    if (!lzin) return 0;
    lzout = fopen(to, "wb");
    if (!lzout) { fclose(lzin); return 0; }

    if (fread(hb, 1, 28, lzin) != 28) lzerr = 1;
    startin(28);
    if (getb() != 'L' || getb() != 'Z' || getb() != '9' || getb() != '1')
        lzerr = 1;
    stub = ((long)h[4] + h[11]) * 16;
    startin(stub);
    for (i = 0; i < 4; i++) info[i] = getw();      /* IP CS SP SS */

    /* Header: fixed part, relocations, padded to 512 bytes */
    startin(stub + 0x158);
    nrel = relocs(0);
    if (nrel < 0) lzerr = 1;
    nh = (unsigned)(((28 + 4 * nrel + 511) / 512) * 32);
    for (i = 0; i < 28; i++) fputc(0, lzout);
    startin(stub + 0x158);
    if (!lzerr && relocs(1) != nrel) lzerr = 1;
    while (!lzerr && ftell(lzout) < (long)nh * 16) fputc(0, lzout);

    /* The program image */
    startin((long)h[4] * 16);
    outlen = ringpos = 0;
    outtotal = 0;
    bitbuf = getw();
    bitcount = 16;
    while (!lzerr) {
        if (getbit()) { putb((byte)getb()); continue; }
        if (!getbit()) {
            n = getbit() << 1;
            n = (n | getbit()) + 2;
            span = getb() | 0xFF00;
        } else {
            span = getb();
            n = getb();
            span |= ((n & 0xF8) << 5) | 0xE000;
            n = (n & 7) + 2;
            if (n == 2) {
                n = getb();
                if (n == 0) break;
                if (n == 1) continue;
                n++;
            }
        }
        if ((long)(unsigned)(0 - span) > outtotal) { lzerr = 1; break; }
        while (n--) putb(ring[(ringpos + span) & 8191]);
    }
    flushout();

    /* Fill in the header. Keep the total memory the same as before. */
    total = (long)nh * 16 + outtotal;
    oldload = ((long)h[2] - 1) * 512 + (h[1] ? h[1] : 512) - (long)h[4] * 16;
    mem = (oldload + 15) / 16 + h[5];
    minalloc = mem - (outtotal + 15) / 16;
    if (minalloc < 0) minalloc = 0;
    h[0] = 0x5A4D;
    h[1] = (unsigned)(total % 512);
    h[2] = (unsigned)((total + 511) / 512);
    h[3] = (unsigned)nrel;
    h[4] = nh;
    h[5] = (unsigned)minalloc;
    h[7] = info[3];                 /* SS */
    h[8] = info[2];                 /* SP */
    h[9] = 0;
    h[10] = info[0];                /* IP */
    h[11] = info[1];                /* CS */
    h[12] = 28;
    h[13] = 0;
    if (fseek(lzout, 0L, SEEK_SET) || fwrite(hb, 1, 28, lzout) != 28)
        lzerr = 1;

    fclose(lzin);
    if (fclose(lzout)) lzerr = 1;
    if (lzerr) remove(to);
    return !lzerr;
}

/* --- Patching ------------------------------------------------------ */

#define BS_PACKED   0
#define BS_UNPACKED 1
#define BS_MOUSE    2
#define BS_WASD     3

static const byte *sitebytes(const bsite_t *p, int state)
{
    if (state == BS_WASD) return p->wasd;
    if (state == BS_MOUSE && p->mouse) return p->mouse;
    return p->orig;
}

static byte sitebuf[256];

static const blake_t *blakeid(const char *name, int *state)
{
    long size, msize;
    unsigned long crc, mcrc;
    int i, s, st, ok;
    FILE *f;

    if (!crcfile(name, NULL, &size, &crc)) return NULL;
    for (i = 0; i < COUNT(blakes); i++) {
        const blake_t *b = &blakes[i];
        if (strcmp(b->exe, blakeexe)) continue;
        if (b->packsize && size == b->packsize && crc == b->packcrc) {
            *state = BS_PACKED;
            return b;
        }
        if (size != b->unpsize || !crcfile(name, b, &msize, &mcrc)
            || mcrc != b->unpcrc) continue;
        f = fopen(name, "rb");
        if (!f) return NULL;
        for (st = BS_UNPACKED; st <= BS_WASD; st++) {
            ok = 1;
            for (s = 0; ok && s < b->nsites; s++) {
                const bsite_t *p = &b->site[s];
                if (!readat(f, p->ofs, sitebuf, p->len)
                    || memcmp(sitebuf, sitebytes(p, st), p->len)) ok = 0;
            }
            if (ok) break;
        }
        fclose(f);
        if (st > BS_WASD) return NULL;
        *state = st;
        return b;
    }
    return NULL;
}

static int setsites(const char *name, const blake_t *b, int state)
{
    FILE *f = fopen(name, "r+b");
    int s, ok = f != NULL;

    for (s = 0; ok && s < b->nsites; s++)
        if (!writeat(f, b->site[s].ofs, sitebytes(&b->site[s], state),
                     b->site[s].len)) ok = 0;
    if (f && fclose(f)) ok = 0;
    return ok;
}

/* The config file's keys from before the first /K are kept in a small
   file named like the backup, with .KEY instead of .ORG, so that /U can
   put back keys the user had chosen. Without it (patched by an older
   WASDLOOK), /U sets the game's original keys. */
#define MAXKEYBYTES 16

static const char *keyfile(void)
{
    static char name[13];

    strcpy(name, blakebak);
    strcpy(strchr(name, '.'), ".KEY");
    return name;
}

static void savekeys(const byte *keys, unsigned n)
{
    FILE *f;

    if (exists(keyfile())) return;
    f = fopen(keyfile(), "wb");
    if (!f || fwrite(keys, 1, n, f) != n) {
        if (f) fclose(f);
        remove(keyfile());
        printf("%s: cannot write. /U will set the original keys.\n",
               keyfile());
        return;
    }
    if (fclose(f)) remove(keyfile());
}

static int loadkeys(byte *keys, unsigned n)
{
    FILE *f = fopen(keyfile(), "rb");
    int ok;

    if (!f) return 0;
    ok = fread(keys, 1, n, f) == n && getc(f) == EOF;
    fclose(f);
    return ok;
}

static int blakecfg(int undo)
{
    FILE *f;
    byte cur[MAXKEYBYTES], saved[MAXKEYBYTES];
    unsigned n = 0, p;
    int i, ok = 1, havesaved = 0;

    f = fopen(bscfgname, "r+b");
    if (!f) {
        if (!undo)
            printf("%s: not found. The game will start with the new keys."
                   "\n", bscfgname);
        return 1;
    }
    for (i = 0; i < ncurkeys; i++) {
        if (!readat(f, curkeys[i].ofs, cur + n, curkeys[i].len)) {
            printf("%s: not a file I know. Not changed.\n", bscfgname);
            fclose(f);
            return -1;
        }
        n += curkeys[i].len;
    }
    if (undo)
        havesaved = loadkeys(saved, n);
    else
        savekeys(cur, n);

    for (i = 0, p = 0; i < ncurkeys; p += curkeys[i].len, i++) {
        const bscfg_t *c = &curkeys[i];
        const byte *b = cur + p;
        const byte *from = undo ? c->wasd : c->stock;
        const byte *to = undo ? (havesaved ? saved + p : c->stock) : c->wasd;

        if (!memcmp(b, to, c->len)) {
            if (!undo)
                printf("%s: %s already set to %s.\n", bscfgname, c->what,
                       c->wasdname);
            continue;
        }
        if (memcmp(b, from, c->len)) {
            printf("%s: you changed the %s yourself. Not changed.\n",
                   bscfgname, c->what);
            if (!undo && i == 0)
                printf("  Your left and right keys now strafe.\n");
            continue;
        }
        if (!writeat(f, c->ofs, to, c->len)) {
            printf("%s: cannot write.\n", bscfgname);
            ok = -1;
            break;
        }
        if (!undo)
            printf("%s: %s set to %s.\n", bscfgname, c->what,
                   c->wasdname);
        else if (!memcmp(to, c->stock, c->len))
            printf("%s: %s set back to %s.\n", bscfgname, c->what,
                   c->stockname);
        else
            printf("%s: %s set back to the ones you had.\n", bscfgname,
                   c->what);
    }
    if (fclose(f)) ok = -1;
    if (undo && ok > 0 && havesaved)
        remove(keyfile());
    return ok;
}

static int bsresult(const blake_t *b, int want)
{
    int state;

    if (blakeid(blakeexe, &state) != b || state != want) {
        printf("  WRITE ERROR! Restore it with: COPY %s %s\n",
               blakebak, blakeexe);
        return -1;
    }
    return 1;
}

/* Returns 1 if fine, 0 if not found, -1 on any problem. */
static int doblake(int undo, int dokeys)
{
    const blake_t *b, *b2;
    int state, state2, want, orig;

    blakekeys = 0;
    if (!exists(blakeexe)) return 0;
    b = blakeid(blakeexe, &state);
    if (!b) {
        printf("%s: not a version I know. Not changed.\n", blakeexe);
        return -1;
    }
    printf("%s: %s\n", blakeexe, b->title);
    hadwasd = (state == BS_WASD);
    blakekeys = (b->cfg != NULL);
    orig = b->packsize ? BS_PACKED : BS_UNPACKED;   /* the original state */

    if (undo) {
        if (state == orig) {
            printf("  Already original.\n");
            return 1;
        }
        b2 = blakeid(blakebak, &state2);
        if (b2 == b && state2 == orig) {
            if (!copyfile(blakebak, blakeexe)) {
                printf("  Cannot write. Restore it with: COPY %s %s\n",
                       blakebak, blakeexe);
                return -1;
            }
            if (bsresult(b, orig) < 0) return -1;
            printf("  Restored to original.\n");
            return 1;
        }
        if (state == BS_UNPACKED) {
            printf("  Already original (unpacked, works the same).\n");
            return 1;
        }
        if (!setsites(blakeexe, b, BS_UNPACKED)
            || bsresult(b, BS_UNPACKED) < 0) return -1;
        if (orig == BS_UNPACKED)
            printf("  Restored to original.\n");
        else
            printf("  Restored. %s was not found, so the game stays"
                   " unpacked.\n  It works the same.\n", blakebak);
        return 1;
    }

    if (dokeys && !b->cfg) {
        printf("  /K is not supported for this game yet. Only the mouse is"
               " changed.\n");
        dokeys = 0;
    }
    want = (dokeys || state == BS_WASD) ? BS_WASD : BS_MOUSE;
    if (state == want) {
        printf("  Already patched.\n");
        return 1;
    }

    /* Back up the original first */
    if (state == orig && !exists(blakebak)) {
        if (!copyfile(blakeexe, blakebak)) {
            printf("  Cannot write backup %s (disk full?). Not changed.\n",
                   blakebak);
            return -1;
        }
        printf("  Backup saved as %s\n", blakebak);
    }

    if (state != BS_PACKED) {
        if (!setsites(blakeexe, b, want) || bsresult(b, want) < 0)
            return -1;
        printf("  Patched.\n");
        return 1;
    }

    /* Packed: unpack to a temporary file, patch, check, swap */
    printf("  Unpacking...\n");
    if (!unlzexe(blakeexe, tmpexe) || !setsites(tmpexe, b, want)
        || blakeid(tmpexe, &state2) != b || state2 != want) {
        remove(tmpexe);
        printf("  Cannot unpack it (disk full?). Not changed.\n");
        return -1;
    }
    if (remove(blakeexe) || rename(tmpexe, blakeexe)) {
        printf("  Rename failed. Restore it with: COPY %s %s\n",
               blakebak, blakeexe);
        return -1;
    }
    printf("  Patched.\n");
    return 1;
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
    int undo = 0, dokeys = 0, invert = 0, speed = SPEED_DEFAULT;
    int found = 0, keyfound = 0, bad = 0, i, r;
    const char *lastcfg = "";

    printf("WASDLOOK 2.6 - mouse and WASD patcher for DOS Doom, Heretic,"
           " Hexen, Strife,\nRise of the Triad, Blake Stone, Corridor 7,"
           " Wolfenstein 3D and Spear of Destiny\n\n");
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
        if (r) found = keyfound = 1;
        if (r < 0) bad = 1;
        if (r > 0 && (undo ? hadwasd : dokeys) && strcmp(lastcfg, g->cfg)) {
            lastcfg = g->cfg;
            if (docfg(g->keys, g->cfg, g->cfgbak, undo) < 0) bad = 1;
        }
    }
    for (i = 0; i < COUNT(blakes); i++) {
        if (i && !strcmp(blakes[i].exe, blakes[i - 1].exe)) continue;
        blakeexe = blakes[i].exe;
        blakebak = blakes[i].bak;
        bscfgname = blakes[i].cfg;
        curkeys = blakes[i].keys;
        ncurkeys = blakes[i].nkeys;
        r = doblake(undo, dokeys);
        if (r) found = 1;
        if (r && blakekeys) keyfound = 1;
        if (r < 0) bad = 1;
        if (r > 0 && blakekeys && (undo ? hadwasd : dokeys)
            && blakecfg(undo) < 0)
            bad = 1;
    }
    if (!found) {
        printf("No supported game here.\n\n");
        return usage();
    }
    if (keyfound && !undo && !dokeys)
        printf("\nMovement keys were not changed. Use /K to set them to"
               " WASD.\n");
    return bad ? 2 : 0;
}
