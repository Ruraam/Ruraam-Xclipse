#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/mman.h>
#include <signal.h>
#include <wayland-client.h>
#include "xdg-shell-client-protocol.h"

static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct wl_subcompositor *subcomp;
static struct xdg_wm_base *xdg_base;
static bool configured;
static uint32_t cb_time;
static long frames_done;

static const struct xdg_surface_listener xsurf_listener;
static void xsurf_configure(void *data, struct xdg_surface *xs, uint32_t serial) {
    (void)data;
    xdg_surface_ack_configure(xs, serial);
    configured = true;
}
static const struct xdg_surface_listener xsurf_listener_impl = { xsurf_configure };

static const struct xdg_toplevel_listener xtop_listener;
static void xtop_configure(void *data, struct xdg_toplevel *xt, int32_t w, int32_t h, struct wl_array *states) {
    (void)data; (void)xt; (void)w; (void)h; (void)states;
}
static void xtop_close(void *data, struct xdg_toplevel *xt) { (void)data; (void)xt; }
static void xtop_configure_bounds(void *data, struct xdg_toplevel *xt, int32_t w, int32_t h) { (void)data; (void)xt; (void)w; (void)h; }
static void xtop_wm_capabilities(void *data, struct xdg_toplevel *xt, struct wl_array *caps) { (void)data; (void)xt; (void)caps; }
static const struct xdg_toplevel_listener xtop_listener_impl = {
    xtop_configure, xtop_close, xtop_configure_bounds, xtop_wm_capabilities,
};

static void registry_add(void *data, struct wl_registry *reg, uint32_t name,
                         const char *iface, uint32_t version) {
    (void)data;
    if (strcmp(iface, "wl_compositor") == 0) {
        uint32_t v = version > 4 ? 4 : version;
        compositor = wl_registry_bind(reg, name, &wl_compositor_interface, v);
    } else if (strcmp(iface, "wl_shm") == 0) {
        shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    } else if (strcmp(iface, "wl_subcompositor") == 0) {
        subcomp = wl_registry_bind(reg, name, &wl_subcompositor_interface, 1);
    } else if (strcmp(iface, "xdg_wm_base") == 0) {
        xdg_base = wl_registry_bind(reg, name, &xdg_wm_base_interface, 3);
    }
}
static void registry_remove(void *data, struct wl_registry *reg, uint32_t name) {
    (void)data; (void)reg; (void)name;
}
static const struct wl_registry_listener registry_listener = { registry_add, registry_remove };

static void frame_done(void *data, struct wl_callback *cb, uint32_t time) {
    (void)data;
    cb_time = time;
    frames_done++;
    wl_callback_destroy(cb);
}
static const struct wl_callback_listener frame_listener = { frame_done };

static struct wl_buffer *make_buffer(int w, int h, uint32_t fill, int partial_seed, int fd_out[1]) {
    int stride = w * 4;
    int size = stride * h;
    int fd = memfd_create("wl-multi", 0);
    if (fd < 0) { perror("memfd_create"); exit(1); }
    if (ftruncate(fd, size) < 0) { perror("ftruncate"); exit(1); }
    uint32_t *px = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (px == MAP_FAILED) { perror("mmap"); exit(1); }
    for (int i = 0; i < w * h; i++) {
        uint32_t v = fill;
        if (partial_seed >= 0) {
            int x = i % w, y = i / w;
            if (x < 120 && y < 120) v = 0xff00ff00u;
            if (x >= w - 80 && y >= h - 80) v = 0xffff0000u;
        }
        px[i] = v;
    }
    munmap(px, size);
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);
    struct wl_buffer *buf = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    *fd_out = size;
    return buf;
}

static struct wl_buffer *make_argb_buffer(int w, int h) {
    int stride = w * 4;
    int size = stride * h;
    int fd = memfd_create("wl-multi-child", 0);
    if (fd < 0) { perror("memfd_create"); exit(1); }
    if (ftruncate(fd, size) < 0) { perror("ftruncate"); exit(1); }
    uint32_t *px = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (px == MAP_FAILED) { perror("mmap"); exit(1); }
    for (int i = 0; i < w * h; i++) {
        int x = i % w, y = i / w;
        px[i] = (((x / 25) + (y / 25)) % 2 == 0) ? 0x80ff00ffu : 0x8000ff00u;
    }
    munmap(px, size);
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);
    struct wl_buffer *buf = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    return buf;
}

static void on_alarm(int sig) { (void)sig; _exit(124); }

int main(int argc, char **argv) {
    int nframes = argc > 1 ? atoi(argv[1]) : 120;
    signal(SIGALRM, on_alarm);
    alarm(30);
    struct wl_display *disp = wl_display_connect(NULL);
    if (!disp) { fprintf(stderr, "cannot connect WAYLAND_DISPLAY=%s\n", getenv("WAYLAND_DISPLAY") ? getenv("WAYLAND_DISPLAY") : "(null)"); return 1; }
    struct wl_registry *reg = wl_display_get_registry(disp);
    wl_registry_add_listener(reg, &registry_listener, NULL);
    wl_display_roundtrip(disp);
    wl_registry_destroy(reg);
    if (!compositor || !shm || !subcomp || !xdg_base) {
        fprintf(stderr, "missing globals compositor=%p shm=%p sub=%p xdg=%p\n",
                (void*)compositor, (void*)shm, (void*)subcomp, (void*)xdg_base);
        return 1;
    }
    struct wl_surface *surf = wl_compositor_create_surface(compositor);
    struct xdg_surface *xsurf = xdg_wm_base_get_xdg_surface(xdg_base, surf);
    xdg_surface_add_listener(xsurf, &xsurf_listener_impl, NULL);
    struct xdg_toplevel *xtop = xdg_surface_get_toplevel(xsurf);
    xdg_toplevel_add_listener(xtop, &xtop_listener_impl, NULL);
    xdg_toplevel_set_app_id(xtop, "org.ruraam.wl-multi");
    xdg_toplevel_set_title(xtop, "wl-multi");
    wl_surface_commit(surf);
    while (!configured) wl_display_dispatch(disp);

    struct wl_surface *child = wl_compositor_create_surface(compositor);
    struct wl_subsurface *sub = wl_subcompositor_get_subsurface(subcomp, child, surf);
    wl_subsurface_set_position(sub, 140, 200);
    struct wl_buffer *child_buf = make_argb_buffer(200, 200);

    int dummy_fd = 0;
    struct wl_buffer *bufs[2];
    bufs[0] = make_buffer(480, 600, 0xff204060u, -1, &dummy_fd);
    bufs[1] = make_buffer(480, 600, 0xff603020u, -1, &dummy_fd);

    for (int f = 0; f < nframes; f++) {
        struct wl_buffer *buf = bufs[f % 2];
        wl_surface_attach(surf, buf, 0, 0);
        if (f % 3 == 0) {
            wl_surface_damage_buffer(surf, 0, 0, 120, 120);
        } else {
            wl_surface_damage_buffer(surf, 0, 0, 480, 600);
        }
        wl_surface_attach(child, child_buf, 0, 0);
        wl_surface_damage_buffer(child, 0, 0, 200, 200);
        wl_surface_commit(child);
        struct wl_callback *cb = wl_surface_frame(surf);
        wl_callback_add_listener(cb, &frame_listener, NULL);
        wl_surface_commit(surf);
        long before = frames_done;
        while (frames_done == before) {
            if (wl_display_dispatch(disp) < 0) { fprintf(stderr, "dispatch error frame %d\n", f); return 1; }
        }
    }
    printf("WL-MULTI frames=%ld last_cb_time=%u\n", frames_done, cb_time);
    return frames_done >= nframes ? 0 : 1;
}
