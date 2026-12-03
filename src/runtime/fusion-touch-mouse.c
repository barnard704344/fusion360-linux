/* Keep X11's mouse emulation, but do not subscribe to native touch events.
 * Scoped to Fusion's Proton process by LD_PRELOAD. Wine loads libXi with
 * dlsym(), so interpose that lookup and leave other X11 clients alone.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int deviceid, mask_len; unsigned char *mask; } EventMask;
typedef int (*SelectEvents)(void *, unsigned long, EventMask *, int);
static SelectEvents real_select;

static int select_mouse_events(void *display, unsigned long window, EventMask *masks, int count)
{
    if (count <= 0) return real_select(display, window, masks, count);
    EventMask *copy = calloc((size_t)count, sizeof(*copy));
    if (!copy) return 1; /* Fail closed: do not restore the crash path. */
    for (int i = 0; i < count; ++i) {
        copy[i] = masks[i];
        copy[i].mask = malloc((size_t)masks[i].mask_len);
        if (!copy[i].mask) {
            for (int j = 0; j < i; ++j) free(copy[j].mask);
            free(copy);
            return 1;
        }
        memcpy(copy[i].mask, masks[i].mask, (size_t)masks[i].mask_len);
        /* XI_TouchBegin..XI_RawTouchEnd, including TouchOwnership. */
        for (int bit = 18; bit <= 24; ++bit)
            if (bit / 8 < copy[i].mask_len)
                copy[i].mask[bit / 8] &= (unsigned char)~(1u << (bit % 8));
    }
    int result = real_select(display, window, copy, count);
    for (int i = 0; i < count; ++i) free(copy[i].mask);
    free(copy);
    return result;
}

void *dlsym(void *handle, const char *name)
{
    void *(*next)(void *, const char *) = dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.2.5");
    void *symbol = next(handle, name);
    if (symbol && strcmp(name, "XISelectEvents") == 0) {
        real_select = (SelectEvents)symbol;
        return select_mouse_events;
    }
    return symbol;
}
