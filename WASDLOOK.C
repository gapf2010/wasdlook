/*
 * WASDLOOK - WASD movement and turn-only mouse for DOS Doom 1.9
 *
 * Patches, in the current directory:
 *   DOOM.EXE     The Ultimate Doom 1.9   (715493 bytes)
 *   DOOM2.EXE    Doom II 1.9             (709905 bytes)
 *   DEFAULT.CFG  the four movement keys
 *
 * What changes in the EXE:
 *   1. G_BuildTiccmd does "forward += mousey;", compiled to ADD EBP,EAX
 *      (01 C5). It becomes two NOPs (90 90), so moving the mouse up or
 *      down no longer walks the player. Turning is not touched.
 *   2. The built-in default keys become W/S/A/D. The game only uses
 *      these when there is no DEFAULT.CFG.
 *
 * Build with Open Watcom (16-bit tiny model .COM):
 *   wcl -0 -os -wx -mt -bcl=com WASDLOOK.C
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NKEYS 4

typedef unsigned char byte;

/* Scancodes, as stored in DEFAULT.CFG and in the EXE's defaults table */
static const char *keyname[NKEYS] =
    { "key_up", "key_down", "key_strafeleft", "key_straferight" };
static const int keystock[NKEYS] = { 72, 80, 51, 52 };  /* Up Down , . */
static const int keywasd[NKEYS]  = { 17, 31, 30, 32 };  /* W  S    A D */

typedef struct {
    const char *name;
    long size;
    long mouse;             /* file offset of ADD EBP,EAX */
    long key[NKEYS];        /* file offsets of the default key values */
} profile_t;

static const profile_t profiles[] = {
    { "The Ultimate Doom 1.9", 715493L, 401817L,
      { 637388L, 637408L, 637428L, 637448L } },
    { "Doom II 1.9",           709905L, 401273L,
      { 632760L, 632780L, 632800L, 632820L } }
};
#define NPROFILES (sizeof(profiles) / sizeof(profiles[0]))

/* Code around the patch, starting at the patch itself:
   add ebp,eax / mov [esp],ebp / test edi,edi / jz +0Bh */
#define SIGLEN 9
static const byte sig[SIGLEN] =
    { 0x01, 0xC5, 0x89, 0x2C, 0x24, 0x85, 0xFF, 0x74, 0x0B };
static const byte nops[2] = { 0x90, 0x90 };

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

/* Reads the current state. Returns 0 if any byte is not what we expect.
   mouse: 1 if patched.  keys: 1 if WASD, 0 if stock. */
static int getstate(FILE *f, const profile_t *p, int *mouse, int *keys)
{
    byte b[SIGLEN];
    int i, v, nwasd = 0;

    if (!readat(f, p->mouse, b, SIGLEN)) return 0;
    if (memcmp(b + 2, sig + 2, SIGLEN - 2)) return 0;
    if (!memcmp(b, sig, 2)) *mouse = 0;
    else if (!memcmp(b, nops, 2)) *mouse = 1;
    else return 0;

    for (i = 0; i < NKEYS; i++) {
        if (!readat(f, p->key[i], b, 4)) return 0;
        if (b[1] || b[2] || b[3]) return 0;
        v = b[0];
        if (v == keywasd[i]) nwasd++;
        else if (v != keystock[i]) return 0;
    }
    if (nwasd != 0 && nwasd != NKEYS) return 0;
    *keys = (nwasd == NKEYS);
    return 1;
}

/* Returns 1 if fine, 0 if not found, -1 on any problem. */
static int doexe(const char *name, const char *backup, int undo, int dokeys)
{
    FILE *f;
    const profile_t *p = NULL;
    long size;
    unsigned i;
    int mouse, keys, wmouse, wkeys, ok = 1;
    byte b;

    f = fopen(name, "rb");
    if (!f) return 0;
    fseek(f, 0L, SEEK_END);
    size = ftell(f);
    for (i = 0; i < NPROFILES; i++)
        if (profiles[i].size == size) p = &profiles[i];
    if (!p || !getstate(f, p, &mouse, &keys)) {
        fclose(f);
        printf("%s: not a version 1.9 I know. Not changed.\n", name);
        return -1;
    }
    fclose(f);
    printf("%s: %s\n", name, p->name);

    wmouse = !undo;
    wkeys = undo ? 0 : (dokeys ? 1 : keys);
    if (mouse == wmouse && keys == wkeys) {
        printf("  Already %s.\n", undo ? "original" : "patched");
        return 1;
    }

    if (!undo && !mouse && !keys && !exists(backup)) {
        if (!copyfile(name, backup)) {
            printf("  Cannot write backup %s (disk full?). Not changed.\n",
                   backup);
            return -1;
        }
        printf("  Backup saved as %s\n", backup);
    }

    f = fopen(name, "r+b");
    if (!f) {
        printf("  Cannot write to it. Try: ATTRIB -R %s\n", name);
        return -1;
    }
    if (!writeat(f, p->mouse, wmouse ? nops : sig, 2)) ok = 0;
    for (i = 0; i < NKEYS; i++) {
        b = (byte)(wkeys ? keywasd[i] : keystock[i]);
        if (!writeat(f, p->key[i], &b, 1)) ok = 0;
    }
    if (fclose(f)) ok = 0;

    /* Read it back */
    f = ok ? fopen(name, "rb") : NULL;
    if (!f || !getstate(f, p, &mouse, &keys)
           || mouse != wmouse || keys != wkeys) ok = 0;
    if (f) fclose(f);
    if (!ok) {
        printf("  WRITE ERROR! Restore it with: COPY %s %s\n", backup, name);
        return -1;
    }
    printf(undo ? "  Restored to original.\n" : "  Patched.\n");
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

static int docfg(int undo)
{
    static const char cfg[] = "DEFAULT.CFG";
    static const char bak[] = "DEFAULT.ORG";
    static const char tmp[] = "DEFAULT.$$$";
    FILE *in, *out;
    int cur[NKEYS], want[NKEYS], old[NKEYS];
    int i, v, start = 1, change = 0, ok = 1;

    if (!readkeys(cfg, cur)) {
        if (!undo)
            printf("DEFAULT.CFG: not found. If you run SETUP later, run"
                   " WASDLOOK again.\n");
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
        printf("DEFAULT.CFG: no change needed.\n");
        return 1;
    }
    if (!undo && !copyfile(cfg, bak)) {
        printf("DEFAULT.CFG: cannot write backup. Not changed.\n");
        return -1;
    }

    in = fopen(cfg, "r");
    out = in ? fopen(tmp, "w") : NULL;
    if (!out) {
        if (in) fclose(in);
        printf("DEFAULT.CFG: cannot write. Not changed.\n");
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
        printf("DEFAULT.CFG: cannot write. Not changed.\n");
        return -1;
    }
    if (rename(tmp, cfg)) {
        printf("DEFAULT.CFG: rename failed. Your settings are in %s\n", tmp);
        return -1;
    }
    printf(undo ? "DEFAULT.CFG: previous keys restored.\n"
                : "DEFAULT.CFG: movement set to WASD (old one is"
                  " DEFAULT.ORG).\n");
    return 1;
}

static int usage(void)
{
    printf("Run it in your Doom or Doom II directory:\n\n"
           "  WASDLOOK      WASD keys, mouse only turns\n"
           "  WASDLOOK /M   only change the mouse, keep my keys\n"
           "  WASDLOOK /U   undo everything\n");
    return 1;
}

int main(int argc, char **argv)
{
    int undo = 0, dokeys = 1, i, r1, r2, r3 = 1;

    printf("WASDLOOK 1.0 - WASD and turn-only mouse for DOS Doom 1.9\n\n");
    for (i = 1; i < argc; i++) {
        if ((argv[i][0] != '/' && argv[i][0] != '-') || argv[i][2])
            return usage();
        switch (argv[i][1]) {
        case 'u': case 'U': undo = 1; break;
        case 'm': case 'M': dokeys = 0; break;
        default: return usage();
        }
    }

    r1 = doexe("DOOM.EXE", "DOOM.ORG", undo, dokeys);
    r2 = doexe("DOOM2.EXE", "DOOM2.ORG", undo, dokeys);
    if (!r1 && !r2) {
        printf("No DOOM.EXE or DOOM2.EXE here.\n\n");
        return usage();
    }
    if ((r1 > 0 || r2 > 0) && (undo || dokeys)) r3 = docfg(undo);
    return (r1 < 0 || r2 < 0 || r3 < 0) ? 2 : 0;
}
