#include "win32k.h"

/*
 * RegisterShellHookWindow, measured on windows 11: a registered window is posted the message of the name SHELLHOOK
 * with what happened in wparam and the window in lparam. a window of the task bar kind is a top level one that is no
 * tool window and has no owner, or asks with WS_EX_APPWINDOW. it is told of when it shows and hides, when its title
 * changes and when it or a window it owns takes the foreground. a window with no owner is first told of with 16 as
 * it is made, shown or not.
 */
#define SHELL_CREATED 1
#define SHELL_DESTROYED 2
#define SHELL_ACTIVATED 4
#define SHELL_REDRAW 6
#define SHELL_MONITOR 16
#define SHELL_HOOKS 32

static HWND g_hooks[SHELL_HOOKS];
static ULONG g_hook_count;

static void post(ULONG code, WND *about)
{
    static const WCHAR name[] = L"SHELLHOOK";
    if (!g_hook_count)
        return;
    UINT msg = AtomAdd(name);
    ULONG kept = 0;
    for (ULONG i = 0; i < g_hook_count; i++) {
        WND *to = WndLookup(g_hooks[i]);
        if (!to || !to->Thread)
            continue;
        g_hooks[kept++] = g_hooks[i];
        if (msg)
            QueuePost(to->Thread, g_hooks[i], msg, code, (LPARAM)(ULONG_PTR)WndHandle(about));
    }
    g_hook_count = kept;
}

static BOOLEAN top_level(WND *w)
{
    return WndIsTopLevel(w) && !(w->ExStyle & 0x80000000u);
}

static BOOLEAN task_kind(WND *w)
{
    return top_level(w) && !(w->ExStyle & WS_EX_TOOLWINDOW) && (!w->Owner || (w->ExStyle & WS_EX_APPWINDOW));
}

/* the window the task bar shows for one: itself, or the first of its owners that is of the kind. */
static WND *task_window(WND *w)
{
    for (ULONG depth = 0; w && depth < 32; w = w->Owner, depth++)
        if (task_kind(w))
            return WndIsVisible(w) ? w : nullptr;
    return nullptr;
}

void ShellWindowMade(WND *w)
{
    if (top_level(w) && !w->Owner && !(w->ExStyle & WS_EX_TOOLWINDOW))
        post(SHELL_MONITOR, w);
}

void ShellWindowShown(WND *w, BOOLEAN shown)
{
    if (!task_kind(w))
        return;
    post(shown ? SHELL_CREATED : SHELL_DESTROYED, w);
    if (shown && InputForeground && task_window(InputForeground) == w)
        post(SHELL_ACTIVATED, w);
}

void ShellWindowRenamed(WND *w)
{
    if (task_kind(w) && WndIsVisible(w))
        post(SHELL_REDRAW, w);
}

void ShellForeground(WND *w)
{
    WND *task = w ? task_window(w) : nullptr;
    if (task)
        post(SHELL_ACTIVATED, task);
}

BOOL NTAPI NtUserRegisterShellHookWindow(HWND hwnd)
{
    UserEnter();
    WND *w = WndLookup(hwnd);
    BOOL ok = FALSE;
    if (!w) {
        W32SetLastError(ERROR_INVALID_WINDOW_HANDLE);
    } else {
        ok = g_hook_count < SHELL_HOOKS;
        for (ULONG i = 0; i < g_hook_count; i++)
            if (g_hooks[i] == WndHandle(w))
                ok = FALSE;
        if (ok)
            g_hooks[g_hook_count++] = WndHandle(w);
    }
    UserLeave();
    return ok;
}

BOOL NTAPI NtUserDeregisterShellHookWindow(HWND hwnd)
{
    UserEnter();
    ULONG kept = 0;
    for (ULONG i = 0; i < g_hook_count; i++)
        if (g_hooks[i] != hwnd)
            g_hooks[kept++] = g_hooks[i];
    g_hook_count = kept;
    UserLeave();
    return TRUE;
}

/*
 * FlashWindowEx: the caption is drawn the other way once, or as the window really is with FLASHW_STOP, and the shell
 * hook windows hear of a redraw as they do on windows 11. the answer is whether the caption was drawn active. no
 * timer flashes it again, and nothing here shows a task bar button to flash.
 */
BOOL NTAPI NtUserFlashWindowEx(const FLASHWINFO *user_info)
{
    FLASHWINFO info;
    if (!user_info || !NT_SUCCESS(MimeCopyFromUser(&info, (PVOID)user_info, sizeof(info))) || info.cbSize != sizeof(info) ||
        (info.dwFlags & ~0xFu)) {
        W32SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    UserEnter();
    WND *w = WndLookup(info.hwnd);
    BOOL was = FALSE;
    if (!w) {
        W32SetLastError(ERROR_INVALID_WINDOW_HANDLE);
    } else {
        was = (w->Flags & WNDF_ACTIVE_FRAME) != 0;
        BOOLEAN stop = !(info.dwFlags & (FLASHW_CAPTION | FLASHW_TRAY));
        BOOLEAN real = W32GetThread() && WndHandle(w) == W32GetThread()->Active && InputForeground == w;
        if (stop ? was != real : (info.dwFlags & FLASHW_CAPTION) != 0) {
            UserReference(&w->Header);
            MsgSend(w, WM_NCACTIVATE, stop ? real : !was, 0);
            BOOLEAN gone = w->Header.Destroyed;
            UserDereference(&w->Header);
            if (gone)
                w = nullptr;
        }
        if (w && !stop && task_kind(w) && WndIsVisible(w))
            post(SHELL_REDRAW, w);
    }
    UserLeave();
    return was;
}
