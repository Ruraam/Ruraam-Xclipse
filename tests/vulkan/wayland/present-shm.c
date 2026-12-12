#define _GNU_SOURCE
#include "window.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

struct shm_frame {
    struct wl_registry *registry;
    struct wl_shm *shm;
    struct wl_shm_pool *pool;
    struct wl_buffer *buffer;
    void *pixels;
    int fd;
    bool xrgb;
    bool released;
};

static void shm_format(void *data, struct wl_shm *shm, uint32_t format)
{
    (void)shm;
    struct shm_frame *frame = data;
    if (format == WL_SHM_FORMAT_XRGB8888)
        frame->xrgb = true;
}

static void registry_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface,
                            uint32_t version)
{
    (void)version;
    static const struct wl_shm_listener formats = {.format = shm_format};
    struct shm_frame *frame = data;
    if (strcmp(interface, wl_shm_interface.name) == 0) {
        frame->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
        if (frame->shm)
            wl_shm_add_listener(frame->shm, &formats, frame);
    }
}

static void registry_remove(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

static void buffer_release(void *data, struct wl_buffer *buffer)
{
    struct shm_frame *frame = data;
    frame->released = true;
    printf("SHM buffer_release id=%u\n", wl_proxy_get_id((struct wl_proxy *)buffer));
}

static bool read_pixels(const char *path, void *pixels, size_t count)
{
    FILE *source = fopen(path, "rb");
    if (!source)
        return false;
    const size_t n = fread(pixels, 1, count, source);
    const bool success = n == count && fgetc(source) == EOF && !ferror(source);
    fclose(source);
    return success;
}

static bool write_pixels(const char *path, const void *pixels, size_t count)
{
    FILE *output = fopen(path, "wb");
    if (!output)
        return false;
    const size_t n = fwrite(pixels, 1, count, output);
    const int close_status = fclose(output);
    return n == count && close_status == 0;
}

static bool present(struct window *w, struct shm_frame *frame, const char *source, const char *copy,
                    int32_t width, int32_t height, size_t bytes)
{
    static const struct wl_registry_listener registry_listener = {registry_global, registry_remove};
    static const struct wl_buffer_listener buffer_listener = {.release = buffer_release};
    if (!open_window(w))
        return false;
    xdg_toplevel_set_title(w->toplevel, "Xclipse 940 - triangle texture (wl_shm)");
    if (w->width != (uint32_t)width || w->height != (uint32_t)height) {
        fprintf(stderr, "ERROR frame %dx%d cannot be used unchanged for configure %ux%u\n", width, height,
                w->width, w->height);
        return false;
    }

    frame->registry = wl_display_get_registry(w->display);
    if (!frame->registry || wl_registry_add_listener(frame->registry, &registry_listener, frame) != 0 ||
        wl_display_roundtrip(w->display) < 0 || !frame->shm ||
        wl_display_roundtrip(w->display) < 0 || !frame->xrgb || w->closed)
        return false;

    frame->fd = memfd_create("ruraam-wayland-readback", MFD_CLOEXEC);
    if (frame->fd < 0 || ftruncate(frame->fd, (off_t)bytes) != 0)
        return false;
    frame->pixels = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, frame->fd, 0);
    if (frame->pixels == MAP_FAILED || !read_pixels(source, frame->pixels, bytes))
        return false;
    printf("SHM cpu_copy_from_verified_GPU_readback bytes=%zu\n", bytes);

    frame->pool = wl_shm_create_pool(frame->shm, frame->fd, (int32_t)bytes);
    if (!frame->pool)
        return false;
    frame->buffer = wl_shm_pool_create_buffer(frame->pool, 0, width, height, width * 4, WL_SHM_FORMAT_XRGB8888);
    if (!frame->buffer || wl_buffer_add_listener(frame->buffer, &buffer_listener, frame) != 0 || !request_frame(w))
        return false;
    xdg_surface_set_window_geometry(w->xdg_surface, 0, 0, width, height);
    wl_surface_attach(w->surface, frame->buffer, 0, 0);
    wl_surface_damage_buffer(w->surface, 0, 0, width, height);
    wl_surface_commit(w->surface);
    printf("SHM attached id=%u %dx%d stride=%d format=XRGB8888\n",
           wl_proxy_get_id((struct wl_proxy *)frame->buffer), width, height, width * 4);

    if (!wait_frame(w) || !write_pixels(copy, frame->pixels, bytes))
        return false;
    puts("WAYLAND holding the single presented frame for 12 seconds");
    return observe_window(w, 12000) && frame->released;
}

static long dimension(const char *argument)
{
    char *end;
    const long value = strtol(argument, &end, 10);
    return *end == '\0' && value >= 64 && value <= 3200 ? value : 0;
}

int main(int argc, char **argv)
{
    if (argc != 5)
        return 2;
    const long width = dimension(argv[1]);
    const long height = dimension(argv[2]);
    if (!width || !height || width * height * 4 > INT_MAX)
        return 2;

    const size_t bytes = (size_t)width * height * 4;
    setvbuf(stdout, NULL, _IOLBF, 0);
    struct window window = {0};
    struct shm_frame frame = {.fd = -1, .pixels = MAP_FAILED};
    const bool success = present(&window, &frame, argv[3], argv[4], (int32_t)width, (int32_t)height, bytes);
    if (!success)
        fprintf(stderr, "ERROR native wl_shm test stopped, display_error=%d released=%d\n",
                window.display ? wl_display_get_error(window.display) : -1, frame.released);
    if (frame.buffer)
        wl_buffer_destroy(frame.buffer);
    if (frame.pool)
        wl_shm_pool_destroy(frame.pool);
    if (frame.shm)
        wl_shm_destroy(frame.shm);
    if (frame.registry)
        wl_registry_destroy(frame.registry);
    close_window(&window);
    if (frame.pixels != MAP_FAILED)
        munmap(frame.pixels, bytes);
    if (frame.fd >= 0)
        close(frame.fd);
    printf("RESULT wl_shm success=%d frame_done=%d buffer_released=%d\n", success, window.frame_done, frame.released);
    return success ? 0 : 1;
}
