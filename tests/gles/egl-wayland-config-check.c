/*
 * Z4-C1 (execution unique bornee, GO proprietaire): initialisation EGL
 * Wayland seule sur le prefixe config-fix. Aucun contexte, aucun dessin.
 * Reussite exigee: eglInitialize OK, >=1 config EGL, >=1 config
 * EGL_WINDOW_BIT portant un format wl_shm annonce (ARGB8888/XRGB8888).
 * Codes: 0=ok 2=init fail 3=connect fail 5=aucune config fenetree utile
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <wayland-client.h>

static void fourcc_str(EGLint v, char out[5]) {
    uint32_t u = (uint32_t)v;
    out[0] = (char)(u & 0xff);
    out[1] = (char)((u >> 8) & 0xff);
    out[2] = (char)((u >> 16) & 0xff);
    out[3] = (char)((u >> 24) & 0xff);
    out[4] = '\0';
}

int main(void) {
    struct wl_display *wl = wl_display_connect(NULL);
    if (!wl) {
        fprintf(stderr, "C1 ERROR wl_display_connect failed\n");
        return 3;
    }
    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, wl, NULL);
    if (display == EGL_NO_DISPLAY) {
        fprintf(stderr, "C1 ERROR eglGetPlatformDisplay err=0x%x\n", eglGetError());
        wl_display_disconnect(wl);
        return 2;
    }
    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        fprintf(stderr, "C1 ERROR eglInitialize err=0x%x\n", eglGetError());
        eglTerminate(display);
        wl_display_disconnect(wl);
        printf("RUN success=0 stage=eglInitialize\n");
        return 2;
    }
    printf("C1 INIT_OK EGL_VERSION=%d.%d vendor=%s\n", major, minor,
           eglQueryString(display, EGL_VENDOR));
    printf("C1 CLIENT_APIS=%s\n", eglQueryString(display, EGL_CLIENT_APIS));

    EGLint num = 0;
    if (!eglGetConfigs(display, NULL, 0, &num)) {
        fprintf(stderr, "C1 ERROR eglGetConfigs count err=0x%x\n", eglGetError());
        eglTerminate(display);
        wl_display_disconnect(wl);
        return 2;
    }
    printf("C1 CONFIGS_TOTAL=%d\n", (int)num);
    EGLConfig *cfgs = calloc(num > 0 ? num : 1, sizeof(EGLConfig));
    EGLint got = 0;
    if (!cfgs || !eglGetConfigs(display, cfgs, num, &got)) {
        fprintf(stderr, "C1 ERROR eglGetConfigs list err=0x%x\n", eglGetError());
        free(cfgs);
        eglTerminate(display);
        wl_display_disconnect(wl);
        return 2;
    }
    int window_count = 0, window_shm_ok = 0;
    for (EGLint i = 0; i < got; i++) {
        EGLint surface_type = 0, visual = 0, r = 0, g = 0, b = 0, a = 0;
        eglGetConfigAttrib(display, cfgs[i], EGL_SURFACE_TYPE, &surface_type);
        if (!(surface_type & EGL_WINDOW_BIT))
            continue;
        window_count++;
        eglGetConfigAttrib(display, cfgs[i], EGL_NATIVE_VISUAL_ID, &visual);
        eglGetConfigAttrib(display, cfgs[i], EGL_RED_SIZE, &r);
        eglGetConfigAttrib(display, cfgs[i], EGL_GREEN_SIZE, &g);
        eglGetConfigAttrib(display, cfgs[i], EGL_BLUE_SIZE, &b);
        eglGetConfigAttrib(display, cfgs[i], EGL_ALPHA_SIZE, &a);
        char fc[5];
        fourcc_str(visual, fc);
        int shm_ok = (visual == 0x34325241 || visual == 0x34325258);
        if (shm_ok)
            window_shm_ok++;
        if (window_count <= 12)
            printf("C1 WINDOW_CFG visual=%s(0x%x) RGBA=%d/%d/%d/%d shm_announced=%d\n",
                   fc, visual, (int)r, (int)g, (int)b, (int)a, shm_ok);
    }
    printf("C1 CONFIGS_WINDOW=%d CONFIGS_WINDOW_SHM=%d\n", window_count, window_shm_ok);
    free(cfgs);
    eglTerminate(display);
    wl_display_disconnect(wl);
    int ok = (got > 0 && window_count > 0 && window_shm_ok > 0);
    printf("RUN success=%d\n", ok);
    return ok ? 0 : 5;
}
