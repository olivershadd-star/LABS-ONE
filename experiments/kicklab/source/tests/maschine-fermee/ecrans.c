// SPDX-License-Identifier: AGPL-3.0-or-later
// Makes two plain files answer like the framebuffers of Maschine+.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <linux/fb.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int ioctl(int file, unsigned long request, ...) {
    static int (*real)(int, unsigned long, ...);
    va_list list;
    va_start(list, request);
    void* argument = va_arg(list, void*);
    va_end(list);
    if (!real)
        real = dlsym(RTLD_NEXT, "ioctl");
    if (request == FBIOGET_VSCREENINFO || request == FBIOGET_FSCREENINFO) {
        char link[64], path[256] = "";
        struct stat info;
        snprintf(link, sizeof link, "/proc/self/fd/%d", file);
        const ssize_t length = readlink(link, path, sizeof path - 1);
        if (length > 0 && strstr(path, "/fb") && !fstat(file, &info)) {
            const int width = (int)(info.st_size / 4 / 272);
            if (request == FBIOGET_VSCREENINFO) {
                struct fb_var_screeninfo* v = argument;
                memset(v, 0, sizeof *v);
                v->xres = v->xres_virtual = width;
                v->yres = v->yres_virtual = 272;
                v->bits_per_pixel = 32;
            } else {
                struct fb_fix_screeninfo* f = argument;
                memset(f, 0, sizeof *f);
                f->line_length = width * 4;
                f->smem_len = info.st_size;
            }
            return 0;
        }
    }
    return real(file, request, argument);
}
