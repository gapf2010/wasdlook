/*
 * WASDLOOKW.C - the Windows version of WASDLOOK: a small window to pick a
 *               game's executable and patch or restore it. The patching
 *               itself is in WLCORE.C, the same code as the DOS version.
 *               Runs on Windows XP and later.
 *
 * Copyright (c) 2026 gapf2010. MIT License, see LICENSE.
 *
 * Build with Open Watcom (32-bit Windows GUI program):
 *   wcl386 -cc -bt=nt -l=nt_win -os -wx WASDLOOKW.C WLCORE.C
 *          comdlg32.lib shell32.lib
 */
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include "WLCORE.H"

#define TITLE "WASDLOOK " WL_VERSION

enum {
    ID_PATH = 100, ID_BROWSE, ID_GAME, ID_STATE, ID_KEYS, ID_SPEED,
    ID_SPEEDTXT, ID_INVERT, ID_PATCH, ID_UNDO, ID_LOG, ID_OPTIONS
};

static HWND win, logbox;
static HFONT font;
static char dir[MAX_PATH], file[MAX_PATH];
static int known;               /* the chosen file is a game we know */
static wlinfo_t info;

/* ------------------------------------------------------------------ */
/* Messages from the engine go to the log box                          */
/* ------------------------------------------------------------------ */

static void addlog(const char *text)
{
    char buf[1024], *d = buf;
    int len;

    for (; *text && d < buf + sizeof(buf) - 2; text++) {
        if (*text == '\n') *d++ = '\r';
        *d++ = *text;
    }
    *d = 0;
    len = GetWindowTextLength(logbox);
    SendMessage(logbox, EM_SETSEL, len, len);
    SendMessage(logbox, EM_REPLACESEL, FALSE, (LPARAM)buf);
}

int wl_printf(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = _vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
    va_end(ap);
    buf[sizeof(buf) - 1] = 0;
    addlog(buf);
    return n;
}

/* ------------------------------------------------------------------ */
/* Window                                                              */
/* ------------------------------------------------------------------ */

static HWND control(const char *cls, const char *text, DWORD style, int x,
                    int y, int w, int h, int id)
{
    HWND c = CreateWindowEx(
        (!strcmp(cls, "EDIT") ? WS_EX_CLIENTEDGE : 0), cls, text,
        WS_CHILD | WS_VISIBLE | style, x, y, w, h, win, (HMENU)id,
        GetModuleHandle(NULL), NULL);
    SendMessage(c, WM_SETFONT, (WPARAM)font, FALSE);
    return c;
}

static void enable(int id, int on)
{
    EnableWindow(GetDlgItem(win, id), on);
}

/* Shows what the chosen file is, and sets the options to match it */
static void refresh(void)
{
    char speed[16];
    int keys, look;

    if (!file[0]) {
        SetDlgItemText(win, ID_GAME, "Choose the game's program file.");
        SetDlgItemText(win, ID_STATE, "");
        known = 0;
    } else {
        known = wl_identify(file, &info);
        if (known) {
            SetDlgItemText(win, ID_GAME, info.title);
            SetDlgItemText(win, ID_STATE,
                info.state == WL_ORIGINAL ? "Original, not patched." :
                info.state == WL_MOUSE ? "Patched." :
                "Patched, with WASD keys.");
        } else {
            SetDlgItemText(win, ID_GAME, info.exe
                ? "Not a version WASDLOOK knows."
                : "Not a game WASDLOOK supports.");
            SetDlgItemText(win, ID_STATE, info.exe
                ? "See the README for the supported versions." : "");
        }
    }

    keys = known && info.haskeys && info.state != WL_WASD;
    look = known && info.haslook;
    enable(ID_KEYS, keys);
    CheckDlgButton(win, ID_KEYS, (known && info.state == WL_WASD)
                   ? BST_CHECKED : BST_UNCHECKED);
    SetDlgItemText(win, ID_KEYS, (known && info.state == WL_WASD)
        ? "WASD keys are set (Undo removes them)"
        : "Set the movement keys to WASD");
    enable(ID_SPEED, look);
    enable(ID_SPEEDTXT, look);
    enable(ID_INVERT, look);
    if (look && info.state != WL_ORIGINAL) {
        sprintf(speed, "%d", info.speed);
        SetDlgItemText(win, ID_SPEED, speed);
        CheckDlgButton(win, ID_INVERT, info.invert ? BST_CHECKED
                                                   : BST_UNCHECKED);
    }
    enable(ID_PATCH, known);
    enable(ID_UNDO, known && info.state != WL_ORIGINAL);
}

/* Takes a full path: remembers its folder and name, and works there */
static void choose(const char *path)
{
    char *slash;

    if (strlen(path) >= sizeof(dir)) return;
    strcpy(dir, path);
    slash = strrchr(dir, '\\');
    if (!slash) return;
    strcpy(file, slash + 1);
    slash[1] = 0;
    SetDlgItemText(win, ID_PATH, path);
    if (!SetCurrentDirectory(dir)) file[0] = 0;
    SetWindowText(logbox, "");
    refresh();
}

static void browse(void)
{
    OPENFILENAME ofn;
    char path[MAX_PATH] = "";

    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = win;
    ofn.lpstrFilter = "Game programs (*.exe)\0*.exe\0All files\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = sizeof(path);
    ofn.lpstrTitle = "Choose the game's program file";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (GetOpenFileName(&ofn)) choose(path);
}

static void run(int undo)
{
    wlopts_t o;
    char buf[16];
    int r;

    o.undo = undo;
    o.dokeys = IsDlgButtonChecked(win, ID_KEYS) == BST_CHECKED;
    o.invert = IsDlgButtonChecked(win, ID_INVERT) == BST_CHECKED;
    o.speed = SPEED_DEFAULT;
    if (!undo && info.haslook) {
        GetDlgItemText(win, ID_SPEED, buf, sizeof(buf));
        o.speed = atoi(buf);
        if (o.speed < 1 || o.speed > SPEED_MAX) {
            MessageBox(win, "The look speed must be a number from 1 to 50."
                       " Lower is faster; the default is 8.", TITLE,
                       MB_OK | MB_ICONWARNING);
            return;
        }
    }
    if (!SetCurrentDirectory(dir)) {
        MessageBox(win, "The game's folder cannot be opened.", TITLE,
                   MB_OK | MB_ICONWARNING);
        return;
    }
    SetCursor(LoadCursor(NULL, IDC_WAIT));
    SetWindowText(logbox, "");
    r = wl_run(&o, file);
    if (r & WL_BAD)
        addlog("\nSomething went wrong. See the messages above.\n");
    refresh();
    SetCursor(LoadCursor(NULL, IDC_ARROW));
}

static void create(void)
{
    char speed[16];

    font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    control("STATIC", "Game program:", 0, 10, 13, 80, 16, -1);
    control("EDIT", "", ES_AUTOHSCROLL | ES_READONLY, 90, 10, 280, 21,
            ID_PATH);
    control("BUTTON", "&Browse...", BS_PUSHBUTTON | WS_TABSTOP, 376, 9, 80,
            23, ID_BROWSE);
    control("STATIC", "Game:", 0, 10, 42, 80, 16, -1);
    control("STATIC", "", SS_LEFTNOWORDWRAP, 90, 42, 366, 16, ID_GAME);
    control("STATIC", "State:", 0, 10, 62, 80, 16, -1);
    control("STATIC", "", SS_LEFTNOWORDWRAP, 90, 62, 366, 16, ID_STATE);

    control("BUTTON", "Options", BS_GROUPBOX, 10, 86, 446, 96, ID_OPTIONS);
    control("BUTTON", "Set the movement keys to WASD",
            BS_AUTOCHECKBOX | WS_TABSTOP, 22, 106, 420, 18, ID_KEYS);
    control("STATIC", "Up/down look speed (1 to 50, lower is faster):", 0,
            22, 133, 250, 16, ID_SPEEDTXT);
    sprintf(speed, "%d", SPEED_DEFAULT);
    control("EDIT", speed, ES_NUMBER | WS_TABSTOP, 272, 130, 40, 21,
            ID_SPEED);
    SendDlgItemMessage(win, ID_SPEED, EM_LIMITTEXT, 2, 0);
    control("BUTTON", "Invert up/down look", BS_AUTOCHECKBOX | WS_TABSTOP,
            22, 156, 420, 18, ID_INVERT);

    control("BUTTON", "&Patch", BS_DEFPUSHBUTTON | WS_TABSTOP, 10, 192, 100,
            26, ID_PATCH);
    control("BUTTON", "&Undo", BS_PUSHBUTTON | WS_TABSTOP, 116, 192, 100,
            26, ID_UNDO);
    logbox = control("EDIT", "", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL
                     | WS_VSCROLL, 10, 228, 446, 150, ID_LOG);
    DragAcceptFiles(win, TRUE);
    refresh();
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    char path[MAX_PATH];

    switch (msg) {
    case WM_CREATE:
        win = w;
        create();
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BROWSE: browse(); break;
        case ID_PATCH:  run(0); break;
        case ID_UNDO:   run(1); break;
        }
        return 0;
    case WM_DROPFILES:
        if (DragQueryFile((HDROP)wp, 0, path, sizeof(path)))
            choose(path);
        DragFinish((HDROP)wp);
        return 0;
    case WM_CTLCOLORSTATIC:
        /* the log box: white, although it is read-only */
        if ((HWND)lp == logbox) {
            SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(w, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASS wc;
    MSG msg;
    RECT r = { 0, 0, 466, 388 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    char arg[MAX_PATH], path[MAX_PATH], *p;

    (void)prev;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hIcon = LoadIcon(inst, MAKEINTRESOURCE(1));
    if (!wc.hIcon) wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WASDLOOKW";
    if (!RegisterClass(&wc)) return 1;
    AdjustWindowRect(&r, style, FALSE);
    if (!CreateWindow("WASDLOOKW", TITLE " - mouse and WASD patcher", style,
                      CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                      r.bottom - r.top, NULL, NULL, inst, NULL))
        return 1;

    /* A file dropped on the program's icon */
    if (cmd && *cmd) {
        p = cmd;
        if (*p == '"') p++;
        strncpy(arg, p, sizeof(arg) - 1);
        arg[sizeof(arg) - 1] = 0;
        p = strchr(arg, '"');
        if (p) *p = 0;
        if (GetFullPathName(arg, sizeof(path), path, NULL)) choose(path);
    }

    ShowWindow(win, show);
    UpdateWindow(win);
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        if (IsDialogMessage(win, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
