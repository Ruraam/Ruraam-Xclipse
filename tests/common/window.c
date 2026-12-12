#define _POSIX_C_SOURCE 200809L
#include "window.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int64_t milliseconds(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0)
        return -1;
    return (int64_t)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}

static int dispatch_until(struct window *w, int64_t deadline)
{
    const int pending = wl_display_dispatch_pending(w->display);
    if (pending != 0)
        return pending;
    const int64_t now = milliseconds();
    if (now < 0)
        return -1;
    if (now >= deadline)
        return 0;
    if (wl_display_prepare_read(w->display) != 0)
        return 1;
    if (wl_display_flush(w->display) < 0) {
        wl_display_cancel_read(w->display);
        return -1;
    }
    struct pollfd fd = {.fd = wl_display_get_fd(w->display), .events = POLLIN};
    const int ready = poll(&fd, 1, (int)(deadline - now));
    if (ready <= 0 || !(fd.revents & POLLIN)) {
        wl_display_cancel_read(w->display);
        if (ready < 0 && errno == EINTR)
            return 1;
        return ready == 0 ? 0 : -1;
    }
    if (wl_display_read_events(w->display) < 0 || wl_display_dispatch_pending(w->display) < 0)
        return -1;
    return 1;
}

static void registry_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface,
                            uint32_t version)
{
    struct window *w = data;
    if (!strcmp(interface, wl_compositor_interface.name))
        w->compositor = wl_registry_bind(registry, name, &wl_compositor_interface, version < 4 ? version : 4);
    if (!strcmp(interface, xdg_wm_base_interface.name))
        w->shell = wl_registry_bind(registry, name, &xdg_wm_base_interface, version < 3 ? version : 3);
}

static void registry_remove(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

static void shell_ping(void *data, struct xdg_wm_base *shell, uint32_t serial)
{
    (void)data;
    xdg_wm_base_pong(shell, serial);
}

static void surface_configure(void *data, struct xdg_surface *surface, uint32_t serial)
{
    struct window *w = data;
    xdg_surface_ack_configure(surface, serial);
    w->configured = true;
    printf("WAYLAND xdg_configure serial=%u size=%ux%u\n", serial, w->width, w->height);
}

static void toplevel_configure(void *data, struct xdg_toplevel *toplevel, int32_t width, int32_t height,
                               struct wl_array *states)
{
    (void)toplevel;
    struct window *w = data;
    if (width > 0)
        w->width = width;
    if (height > 0)
        w->height = height;
    bool active = false;
    uint32_t *state;
    wl_array_for_each(state, states) {
        if (*state == XDG_TOPLEVEL_STATE_ACTIVATED)
            active = true;
    }
    printf("WAYLAND toplevel_configure suggested=%dx%d active=%u\n", width, height, active);
}

static void toplevel_close(void *data, struct xdg_toplevel *toplevel)
{
    (void)toplevel;
    struct window *w = data;
    w->closed = true;
    puts("WAYLAND close received");
}

static void frame_done(void *data, struct wl_callback *frame, uint32_t time)
{
    struct window *w = data;
    w->frame_done = true;
    printf("WAYLAND frame_done callback=%u server_ms=%u\n", wl_proxy_get_id((struct wl_proxy *)frame), time);
    wl_callback_destroy(frame);
    w->frame = NULL;
}

bool open_window(struct window *w)
{
    static const struct wl_registry_listener registry_listener = {registry_global, registry_remove};
    static const struct xdg_wm_base_listener shell_listener = {.ping = shell_ping};
    static const struct xdg_surface_listener surface_listener = {.configure = surface_configure};
    static const struct xdg_toplevel_listener toplevel_listener = {
        .configure = toplevel_configure, .close = toplevel_close,
    };
    w->display = wl_display_connect(NULL);
    if (!w->display)
        return false;
    w->registry = wl_display_get_registry(w->display);
    if (!w->registry || wl_registry_add_listener(w->registry, &registry_listener, w) != 0 ||
        wl_display_roundtrip(w->display) < 0 || !w->compositor || !w->shell)
        return false;
    if (xdg_wm_base_add_listener(w->shell, &shell_listener, w) != 0)
        return false;
    w->surface = wl_compositor_create_surface(w->compositor);
    if (!w->surface)
        return false;
    w->xdg_surface = xdg_wm_base_get_xdg_surface(w->shell, w->surface);
    if (!w->xdg_surface || xdg_surface_add_listener(w->xdg_surface, &surface_listener, w) != 0)
        return false;
    w->toplevel = xdg_surface_get_toplevel(w->xdg_surface);
    if (!w->toplevel || xdg_toplevel_add_listener(w->toplevel, &toplevel_listener, w) != 0)
        return false;
    xdg_toplevel_set_title(w->toplevel, "Xclipse 940 - triangle texture Vulkan");
    xdg_toplevel_set_app_id(w->toplevel, "org.ruraam.xclipse.wayland-probe");
    w->width = 320;
    w->height = 384;
    wl_surface_commit(w->surface);

    const int64_t deadline = milliseconds() + 7000;
    while (!w->configured && !w->closed && dispatch_until(w, deadline) > 0) {}
    return w->configured && !w->closed && wl_display_get_error(w->display) == 0;
}

bool request_frame(struct window *w)
{
    static const struct wl_callback_listener listener = {.done = frame_done};
    w->frame = wl_surface_frame(w->surface);
    return w->frame && wl_callback_add_listener(w->frame, &listener, w) == 0;
}

bool wait_frame(struct window *w)
{
    const int64_t deadline = milliseconds() + 5000;
    while (!w->frame_done && !w->closed && dispatch_until(w, deadline) > 0) {}
    return w->frame_done && wl_display_get_error(w->display) == 0;
}

bool observe_window(struct window *w, uint32_t duration_ms)
{
    const int64_t deadline = milliseconds() + duration_ms;
    while (!w->closed) {
        const int dispatched = dispatch_until(w, deadline);
        if (dispatched <= 0)
            return dispatched == 0 && wl_display_get_error(w->display) == 0;
    }
    return true;
}

void close_window(struct window *w)
{
    if (!w->display)
        return;
    if (w->frame)
        wl_callback_destroy(w->frame);
    if (w->toplevel)
        xdg_toplevel_destroy(w->toplevel);
    if (w->xdg_surface)
        xdg_surface_destroy(w->xdg_surface);
    if (w->surface)
        wl_surface_destroy(w->surface);
    if (w->shell)
        xdg_wm_base_destroy(w->shell);
    if (w->compositor)
        wl_compositor_destroy(w->compositor);
    if (w->registry)
        wl_registry_destroy(w->registry);
    wl_display_flush(w->display);
    wl_display_disconnect(w->display);
}
