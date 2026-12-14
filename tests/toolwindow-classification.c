/* Run under Wine in a test prefix, or the existing Fusion prefix.
 * Only creates its own off-screen windows; does not enumerate Fusion windows. */
#define WinMain fixer_daemon_main
#include "../src/toolwindow-fixer/fusion-toolwindow-fixer.c"
#undef WinMain
#include <assert.h>

static HWND popup(HWND owner, DWORD ex, int width, int height, BOOL visible)
{
    HWND w = CreateWindowExW(ex, L"STATIC", L"Fixer classification test",
                            WS_POPUP | (visible ? WS_VISIBLE : 0),
                            -10000, -10000, width, height, owner, NULL,
                            GetModuleHandleW(NULL), NULL);
    assert(w);
    return w;
}

int main(void)
{
    RECT area = {1920, 30, 3840, 1030};
    RECT short_panel = {3400, 320, 3750, 640};
    RECT tall = {3400, 80, 3750, 980};
    RECT strip_rect = {3400, 320, 3750, 350};
    RECT outside = {100, 320, 450, 640};
    fit_command(&short_panel, area);
    assert(short_panel.top == 230 && short_panel.bottom == 1030);
    assert(short_panel.left == 3400 && short_panel.right == 3750);
    fit_command(&tall, area);
    fit_command(&strip_rect, area);
    fit_command(&outside, area);
    assert(tall.top == 80 && tall.bottom == 980);
    assert(strip_rect.bottom == 350 && outside.bottom == 640);
    HWND owner = popup(NULL, 0, 1920, 1128, TRUE);
    HWND panel = popup(owner, WS_EX_LAYERED | WS_EX_TOOLWINDOW, 300, 928, TRUE);
    HWND overlay = popup(owner, WS_EX_LAYERED | WS_EX_TOOLWINDOW, 1920, 1158, TRUE);
    HWND command = popup(owner, WS_EX_TOOLWINDOW, 366, 772, TRUE);
    HWND strip = popup(owner, WS_EX_TOOLWINDOW, 300, 25, TRUE);
    HWND hidden = popup(owner, WS_EX_TOOLWINDOW, 300, 928, FALSE);
    HWND helper = popup(owner, WS_EX_TOOLWINDOW, 1, 1, TRUE);
    /* Exercise the title, owner, style and work-area guards together. */
    HWND sample = popup(NULL, 0, 1000, 800, FALSE);
    HWND child = popup(sample, WS_EX_TOOLWINDOW, 300, 200, FALSE);
    RECT test = {500, 180, 800, 380};
    g_target_pid = GetCurrentProcessId();
    SetWindowTextW(sample, L"Sample - Autodesk Fusion");
    MoveWindow(sample, 50, 50, 1000, 800, FALSE);
    MoveWindow(child, 500, 180, 300, 200, FALSE);
    size_command(child, &test, WS_EX_TOOLWINDOW);
    assert(test.bottom == 380);
    SetWindowTextW(child, L"Fusion360");
    size_command(child, &test, WS_EX_TOOLWINDOW | WS_EX_LAYERED);
    assert(test.bottom == 380);
    size_command(child, &test, WS_EX_TOOLWINDOW);
    assert(test.bottom - test.top > 200 && test.bottom <= 850);
    DestroyWindow(child);
    DestroyWindow(sample);
    puts("PASS: command height, monitor bounds, title and layered exclusions");
    assert(needs_fix(panel));
    assert(!needs_fix(overlay)); /* opacity has not been set yet */
    SetLayeredWindowAttributes(overlay, 0, 128, LWA_ALPHA);
    assert(!needs_fix(overlay));
    assert(needs_fix(command));
    assert(needs_fix(strip));
    assert(!needs_fix(hidden));
    assert(!needs_fix(helper));
    assert(!needs_fix(owner));
    assert(layout_ready(command, 100));
    assert(!layout_ready(panel, 100));
    assert(!layout_ready(panel, 2000));
    MoveWindow(panel, -10000, -10000, 300, 820, FALSE);
    assert(!layout_ready(panel, 2100));
    assert(!layout_ready(panel, 4000));
    assert(layout_ready(panel, 4100));
    puts("PASS: Browser waits for stable geometry while commands stay fast");
    fix_window(panel);
    assert(GetWindowLongPtrW(panel, GWL_EXSTYLE) & WS_EX_APPWINDOW);
    assert(!(GetWindowLongPtrW(panel, GWL_STYLE) & WS_THICKFRAME));
    assert(!needs_fix(panel));
    fix_window(command);
    assert(GetWindowLongPtrW(command, GWL_STYLE) & WS_THICKFRAME);
    fix_window(strip);
    assert(!(GetWindowLongPtrW(strip, GWL_STYLE) & WS_THICKFRAME));
    DestroyWindow(panel);
    DestroyWindow(overlay);
    DestroyWindow(command);
    DestroyWindow(strip);
    DestroyWindow(hidden);
    DestroyWindow(helper);
    DestroyWindow(owner);
    puts("PASS: layered panel, modal overlay before/after opacity, command resize, strip, hidden/helper windows, idempotence");
    return 0;
}
