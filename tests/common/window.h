#ifndef RURAAM_WINDOW_H
#define RURAAM_WINDOW_H

#include <stdbool.h>
#include <stdint.h>
#include <wayland-client.h>
#include "xdg-shell-client.h"

struct window {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct xdg_wm_base *shell;
    struct wl_surface *surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *toplevel;
    struct wl_callback *frame;
    uint32_t width;
    uint32_t height;
    bool configured;
    bool closed;
    bool frame_done;
};

bool open_window(struct window *w);
bool request_frame(struct window *w);
bool wait_frame(struct window *w);
bool observe_window(struct window *w, uint32_t milliseconds);
void close_window(struct window *w);

#endif
