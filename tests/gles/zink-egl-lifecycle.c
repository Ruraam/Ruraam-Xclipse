/*
 * Z4-B2 lifecycle (execution unique bornee, GO Z4-B-FIX, seulement apres
 * PASS multiframe): creation surface -> rendu -> tentative de
 * redimensionnement -> destruction/recreation de surface EGL -> rendu ->
 * fermeture complete (EGL + fenetre) -> reouverture -> rendu.
 * Decalage texture cote CPU par phase (glTexSubImage2D), aucun fract().
 * Callbacks propres a la sonde annules avant les destructions EGL;
 * callbacks internes Mesa/Kopper jamais touches. Etapes de nettoyage
 * logguees (le watchdog externe du lanceur borne le tout).
 * Codes: 0=ok 2=EGLinit 3=fallback 4=RADV non verifie 6=GL/shader
 *        7=swap 8=callback 9=fenetre 64=usage
 * Usage: zink-egl-lifecycle <phase_dir>
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <wayland-client.h>
#include <wayland-egl.h>

#include "window.h"

enum { TEX_W = 37, TEX_H = 35 };

struct session {
    struct wl_egl_window *egl_window;
    EGLDisplay display;
    EGLConfig config;
    EGLContext context;
    EGLSurface surface;
    GLuint program, vs, fs, src_tex, fbo_tex, fbo, vbo, vao;
    EGLint surf_w, surf_h;
    int initialized;
};

static const char *glstr(GLenum name) {
    const unsigned char *s = glGetString(name);
    return s ? (const char *)s : "(null)";
}
static int contains_ci(const char *s, const char *needle) {
    return s && strcasestr(s, needle) != NULL;
}
static GLuint compile_shader(GLenum type, const char *src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        glGetShaderInfoLog(sh, sizeof(log), &n, log);
        fprintf(stderr, "ERROR shader compile type=0x%x log=%s\n", type, log);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}
static void pattern_px(uint32_t x, uint32_t y, uint8_t rgba[4]) {
    rgba[0] = (uint8_t)(29 * x + 11 * y + 0x21);
    rgba[1] = (uint8_t)(7 * x + 43 * y + 0x6a);
    rgba[2] = (uint8_t)((17 * x) ^ (31 * y) ^ 0xa5);
    rgba[3] = (uint8_t)(0x80 + ((5 * x + 3 * y) & 0x7f));
}
static int upload_shifted(struct session *s, int offset) {
    static uint8_t shifted[TEX_W * TEX_H * 4];
    if (eglGetCurrentContext() != s->context) {
        fprintf(stderr, "ERROR upload_shifted: texture context is not current\n");
        return 6;
    }
    for (uint32_t y = 0; y < TEX_H; y++)
        for (uint32_t x = 0; x < TEX_W; x++)
            pattern_px((x + offset) % TEX_W, y, &shifted[(y * TEX_W + x) * 4]);
    glBindTexture(GL_TEXTURE_2D, s->src_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TEX_W, TEX_H, GL_RGBA, GL_UNSIGNED_BYTE, shifted);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(stderr, "ERROR glGetError=0x%x after TexSubImage (offset=%d)\n", err, offset);
        return 6;
    }
    return 0;
}

/* Allocation initiale du stockage (glTexImage2D AVANT tout TexSubImage). */
static int alloc_texture_storage(struct session *s) {
    static uint8_t tex[TEX_W * TEX_H * 4];
    if (eglGetCurrentContext() != s->context) {
        fprintf(stderr, "ERROR alloc_texture_storage: context is not current\n");
        return 6;
    }
    for (uint32_t y = 0; y < TEX_H; y++)
        for (uint32_t x = 0; x < TEX_W; x++)
            pattern_px(x, y, &tex[(y * TEX_W + x) * 4]);
    glBindTexture(GL_TEXTURE_2D, s->src_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TEX_W, TEX_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        fprintf(stderr, "ERROR glGetError=0x%x after TexImage2D alloc\n", err);
        return 6;
    }
    return 0;
}

static int make_fbo(struct session *s) {
    glGenTextures(1, &s->fbo_tex);
    glBindTexture(GL_TEXTURE_2D, s->fbo_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, s->surf_w, s->surf_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &s->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, s->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s->fbo_tex, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "ERROR fbo incomplete status=0x%x\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));
        return 6;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return 0;
}

static int init_session(struct window *w, struct session *s) {
    memset(s, 0, sizeof(*s));
    s->egl_window = wl_egl_window_create(w->surface, (int)w->width, (int)w->height);
    if (!s->egl_window) { fprintf(stderr, "ERROR wl_egl_window_create\n"); return 9; }
    s->display = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, w->display, NULL);
    if (s->display == EGL_NO_DISPLAY) {
        fprintf(stderr, "ERROR eglGetPlatformDisplay err=0x%x\n", eglGetError());
        return 2;
    }
    EGLint major = 0, minor = 0;
    if (!eglInitialize(s->display, &major, &minor)) {
        fprintf(stderr, "ERROR eglInitialize err=0x%x\n", eglGetError());
        return 2;
    }
    printf("SESSION EGL_VERSION=%d.%d vendor=%s\n", major, minor, eglQueryString(s->display, EGL_VENDOR));
    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE
    };
    EGLint num_configs = 0;
    if (!eglChooseConfig(s->display, config_attribs, &s->config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig err=0x%x\n", eglGetError());
        return 2;
    }
    const EGLint ctx_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3, EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE
    };
    s->context = eglCreateContext(s->display, s->config, EGL_NO_CONTEXT, ctx_attribs);
    if (s->context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext err=0x%x\n", eglGetError());
        return 2;
    }
    s->surface = eglCreateWindowSurface(s->display, s->config,
                                         (EGLNativeWindowType)s->egl_window, NULL);
    if (s->surface == EGL_NO_SURFACE) {
        fprintf(stderr, "ERROR eglCreateWindowSurface err=0x%x\n", eglGetError());
        return 2;
    }
    if (!eglMakeCurrent(s->display, s->surface, s->surface, s->context)) {
        fprintf(stderr, "ERROR eglMakeCurrent err=0x%x\n", eglGetError());
        return 2;
    }
    printf("SESSION GL_RENDERER=%s GL_VERSION=%s\n", glstr(GL_RENDERER), glstr(GL_VERSION));
    const char *renderer = glstr(GL_RENDERER);
    const char *vendor = glstr(GL_VENDOR);
    if (contains_ci(renderer, "llvmpipe") || contains_ci(renderer, "softpipe") ||
        contains_ci(renderer, "swrast") || contains_ci(vendor, "llvmpipe") || contains_ci(vendor, "software")) {
        fprintf(stderr, "ERROR software fallback detected\n");
        return 3;
    }
    if (!contains_ci(renderer, "zink") ||
        !(contains_ci(renderer, "radv") || contains_ci(renderer, "magellan"))) {
        fprintf(stderr, "ERROR RADV/Zink not verified in GL_RENDERER=%s\n", renderer);
        return 4;
    }
    printf("SESSION RADV_PATH=verified\n");
    static const char *vs_src =
        "#version 300 es\n"
        "layout(location = 0) in vec2 pos;\n"
        "out vec2 uv;\n"
        "void main() { uv = 0.5 * pos + 0.5; gl_Position = vec4(pos, 0.0, 1.0); }\n";
    static const char *fs_src =
        "#version 300 es\n"
        "precision mediump float;\n"
        "in vec2 uv;\n"
        "uniform sampler2D tex;\n"
        "out vec4 fragColor;\n"
        "void main() { fragColor = texture(tex, uv); }\n";
    s->vs = compile_shader(GL_VERTEX_SHADER, vs_src);
    s->fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
    if (!s->vs || !s->fs) return 6;
    s->program = glCreateProgram();
    glAttachShader(s->program, s->vs);
    glAttachShader(s->program, s->fs);
    glLinkProgram(s->program);
    GLint ok = 0;
    glGetProgramiv(s->program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]; GLsizei n = 0;
        glGetProgramInfoLog(s->program, sizeof(log), &n, log);
        fprintf(stderr, "ERROR program link log=%s\n", log);
        return 6;
    }
    glGenTextures(1, &s->src_tex);
    glBindTexture(GL_TEXTURE_2D, s->src_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    { int arc = alloc_texture_storage(s); if (arc) return arc; }
    static const float pos[] = { -1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f };
    glGenVertexArrays(1, &s->vao);
    glBindVertexArray(s->vao);
    glGenBuffers(1, &s->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, s->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pos), pos, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    eglQuerySurface(s->display, s->surface, EGL_WIDTH, &s->surf_w);
    eglQuerySurface(s->display, s->surface, EGL_HEIGHT, &s->surf_h);
    if (eglGetCurrentContext() != s->context) {
        fprintf(stderr, "ERROR init_session: context lost before FBO creation\n");
        return 6;
    }
    int rc = make_fbo(s);
    if (rc) return rc;
    if (glGetError() != GL_NO_ERROR) return 6;
    s->initialized = 1;
    printf("SESSION ready surface=%dx%d\n", (int)s->surf_w, (int)s->surf_h);
    fflush(stdout);
    return 0;
}

static void cancel_own_frame_callback(struct window *w) {
    if (w->frame) {
        printf("CLEANUP cancel own pending frame callback\n");
        fflush(stdout);
        wl_callback_destroy(w->frame);
        w->frame = NULL;
    }
}

static void destroy_gl_objects(struct session *s) {
    if (s->fbo) glDeleteFramebuffers(1, &s->fbo);
    if (s->fbo_tex) glDeleteTextures(1, &s->fbo_tex);
    if (s->src_tex) glDeleteTextures(1, &s->src_tex);
    if (s->vbo) glDeleteBuffers(1, &s->vbo);
    if (s->vao) glDeleteVertexArrays(1, &s->vao);
    if (s->program) glDeleteProgram(s->program);
    if (s->vs) glDeleteShader(s->vs);
    if (s->fs) glDeleteShader(s->fs);
}

static int render_phase(struct window *w, struct session *s, int offset, const char *outpath) {
    if (eglGetCurrentContext() != s->context) {
        fprintf(stderr, "ERROR render_phase: session context is not current\n");
        return 6;
    }
    { int urc = upload_shifted(s, offset); if (urc) return urc; }
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) { fprintf(stderr, "ERROR glGetError=0x%x after TexSubImage\n", err); return 6; }
    glUseProgram(s->program);
    GLint texloc = glGetUniformLocation(s->program, "tex");
    glBindFramebuffer(GL_FRAMEBUFFER, s->fbo);
    glViewport(0, 0, s->surf_w, s->surf_h);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s->src_tex);
    glUniform1i(texloc, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glFinish();
    err = glGetError();
    if (err != GL_NO_ERROR) { fprintf(stderr, "ERROR glGetError=0x%x after draw\n", err); return 6; }
    uint8_t *pixels = malloc((size_t)s->surf_w * s->surf_h * 4);
    if (!pixels) { fprintf(stderr, "ERROR malloc\n"); return 6; }
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, s->surf_w, s->surf_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    err = glGetError();
    if (err != GL_NO_ERROR) { free(pixels); fprintf(stderr, "ERROR glGetError=0x%x after readPixels\n", err); return 6; }
    FILE *out = fopen(outpath, "wb");
    if (!out) { free(pixels); fprintf(stderr, "ERROR cannot open %s\n", outpath); return 6; }
    fwrite(pixels, 1, (size_t)s->surf_w * s->surf_h * 4, out);
    fclose(out);
    free(pixels);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, s->surf_w, s->surf_h);
    glBindTexture(GL_TEXTURE_2D, s->fbo_tex);
    glUniform1i(texloc, 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glFinish();
    err = glGetError();
    if (err != GL_NO_ERROR) { fprintf(stderr, "ERROR glGetError=0x%x after blit\n", err); return 6; }
    w->frame_done = false;
    if (!request_frame(w)) { fprintf(stderr, "ERROR frame request\n"); return 8; }
    if (!eglSwapBuffers(s->display, s->surface)) {
        fprintf(stderr, "ERROR eglSwapBuffers err=0x%x\n", eglGetError());
        return 7;
    }
    printf("PHASE offset=%d size=%dx%d swap=success\n", offset, (int)s->surf_w, (int)s->surf_h);
    fflush(stdout);
    if (!wait_frame(w)) { fprintf(stderr, "ERROR frame callback timeout\n"); return 8; }
    printf("PHASE offset=%d callback=received\n", offset);
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <phase_dir>\n", argv[0]);
        return 64;
    }
    char p1[512], p2p[512], p3[512];
    snprintf(p1, sizeof(p1), "%s/phase1.rgba", argv[1]);
    snprintf(p2p, sizeof(p2p), "%s/phase2.rgba", argv[1]);
    snprintf(p3, sizeof(p3), "%s/phase3.rgba", argv[1]);

    struct window w;
    struct session s;
    int result = 0;
    memset(&w, 0, sizeof(w));
    if (!open_window(&w)) { fprintf(stderr, "ERROR open_window\n"); close_window(&w); return 9; }
    printf("WINDOW1 configured %ux%u\n", w.width, w.height);
    result = init_session(&w, &s);
    if (result) goto out_session;
    result = render_phase(&w, &s, 0, p1);
    if (result) goto out_session;

    /* Tentative de redimensionnement: documenter l'effet reel. */
    {
        EGLint before_w = s.surf_w, before_h = s.surf_h;
        wl_egl_window_resize(s.egl_window, 360, 640, 0, 0);
        observe_window(&w, 1000);
        eglQuerySurface(s.display, s.surface, EGL_WIDTH, &s.surf_w);
        eglQuerySurface(s.display, s.surface, EGL_HEIGHT, &s.surf_h);
        printf("RESIZE requested=360x640 surface_before=%dx%d surface_after=%dx%d window=%ux%u effective=%d\n",
               (int)before_w, (int)before_h, (int)s.surf_w, (int)s.surf_h,
               w.width, w.height, (s.surf_w == 360 && s.surf_h == 640));
        fflush(stdout);
    }

    /* Destruction/recreation de la surface EGL (contexte conserve). */
    printf("LIFECYCLE destroy+recreate EGL surface\n");
    fflush(stdout);
    cancel_own_frame_callback(&w);
    eglMakeCurrent(s.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(s.display, s.surface);
    wl_egl_window_destroy(s.egl_window);
    if (s.fbo) glDeleteFramebuffers(1, &s.fbo);
    if (s.fbo_tex) glDeleteTextures(1, &s.fbo_tex);
    s.fbo = 0; s.fbo_tex = 0;
    s.egl_window = wl_egl_window_create(w.surface, (int)w.width, (int)w.height);
    if (!s.egl_window) { fprintf(stderr, "ERROR wl_egl_window_create (recreate)\n"); result = 9; goto out_session; }
    s.surface = eglCreateWindowSurface(s.display, s.config, (EGLNativeWindowType)s.egl_window, NULL);
    if (s.surface == EGL_NO_SURFACE) { fprintf(stderr, "ERROR recreate surface err=0x%x\n", eglGetError()); result = 2; goto out_session; }
    if (!eglMakeCurrent(s.display, s.surface, s.surface, s.context)) {
        fprintf(stderr, "ERROR makeCurrent (recreate) err=0x%x\n", eglGetError());
        result = 2; goto out_session;
    }
    eglQuerySurface(s.display, s.surface, EGL_WIDTH, &s.surf_w);
    eglQuerySurface(s.display, s.surface, EGL_HEIGHT, &s.surf_h);
    printf("SURFACE recreated size=%dx%d\n", (int)s.surf_w, (int)s.surf_h);
    result = make_fbo(&s);
    if (result) goto out_session;
    result = render_phase(&w, &s, 1, p2p);
    if (result) goto out_session;

    /* Fermeture complete puis reouverture (nouvelle connexion + EGL). */
    printf("LIFECYCLE full close and reopen\n");
    fflush(stdout);
    cancel_own_frame_callback(&w);
    destroy_gl_objects(&s);
    eglMakeCurrent(s.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    printf("CLEANUP stage=destroy-surface-reopen\n"); fflush(stdout);
    eglDestroySurface(s.display, s.surface);
    eglDestroyContext(s.display, s.context);
    printf("CLEANUP stage=egl-terminate-reopen\n"); fflush(stdout);
    eglTerminate(s.display);
    wl_egl_window_destroy(s.egl_window);
    close_window(&w);
    memset(&w, 0, sizeof(w));
    memset(&s, 0, sizeof(s));
    if (!open_window(&w)) { fprintf(stderr, "ERROR reopen window\n"); close_window(&w); return 9; }
    printf("WINDOW2 reopened configured %ux%u\n", w.width, w.height);
    result = init_session(&w, &s);
    if (result) goto out_session;
    result = render_phase(&w, &s, 2, p3);
    if (result) goto out_session;

out_session:
    if (s.initialized || s.display || s.context || s.surface) {
        /* GL objects only deletable while a context is current. */
        if (s.context && eglGetCurrentContext() == s.context) {
            cancel_own_frame_callback(&w);
            destroy_gl_objects(&s);
        }
        printf("CLEANUP stage=final-destroy\n"); fflush(stdout);
        cancel_own_frame_callback(&w);
        eglMakeCurrent(s.display ? s.display : EGL_NO_DISPLAY,
                       EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (s.surface && s.surface != EGL_NO_SURFACE) eglDestroySurface(s.display, s.surface);
        if (s.context && s.context != EGL_NO_CONTEXT) eglDestroyContext(s.display, s.context);
        printf("CLEANUP stage=final-terminate\n"); fflush(stdout);
        if (s.display && s.display != EGL_NO_DISPLAY) eglTerminate(s.display);
        if (s.egl_window) wl_egl_window_destroy(s.egl_window);
    } else if (s.egl_window) {
        wl_egl_window_destroy(s.egl_window);
    }
    close_window(&w);
    printf("RUN success=%d\n", result == 0);
    return result;
}
