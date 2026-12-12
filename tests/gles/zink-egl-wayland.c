/*
 * Z4-A (execution unique bornee par run-z4a-present.sh, GO proprietaire):
 * premiere presentation OpenGL ES materielle sur le compositeur Wayland
 * natif OmaLauncher (sans Weston). xdg-shell + wl_egl_window +
 * EGL_PLATFORM_WAYLAND_KHR, contexte ES3, triangle plein ecran texture
 * deterministe (motif baseline 37x35 nearest) rendu dans un FBO de la
 * taille reelle de la fenetre, readback avant presentation, blit vers
 * la surface EGL, eglSwapBuffers, frame callback, maintien visible 10 s.
 * Refus avant rendu si fallback logiciel ou Zink/RADV non verifies.
 * Codes: 0=ok 2=EGLinit 3=fallback 4=RADV non verifie 6=GL/shader
 *        7=swap 8=frame callback 9=fenetre/configure 64=usage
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
static void pattern(uint32_t x, uint32_t y, uint8_t rgba[4]) {
    rgba[0] = (uint8_t)(29 * x + 11 * y + 0x21);
    rgba[1] = (uint8_t)(7 * x + 43 * y + 0x6a);
    rgba[2] = (uint8_t)((17 * x) ^ (31 * y) ^ 0xa5);
    rgba[3] = (uint8_t)(0x80 + ((5 * x + 3 * y) & 0x7f));
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <texture.rgba> <render.rgba>\n", argv[0]);
        return 64;
    }
    struct window w;
    memset(&w, 0, sizeof(w));
    if (!open_window(&w)) {
        fprintf(stderr, "ERROR open_window/configure failed\n");
        close_window(&w);
        return 9;
    }
    printf("WINDOW configured size=%ux%u\n", w.width, w.height);

    struct wl_egl_window *egl_window = wl_egl_window_create(w.surface, (int)w.width, (int)w.height);
    if (!egl_window) {
        fprintf(stderr, "ERROR wl_egl_window_create failed\n");
        close_window(&w);
        return 9;
    }

    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, w.display, NULL);
    if (display == EGL_NO_DISPLAY) {
        fprintf(stderr, "ERROR eglGetPlatformDisplay(WAYLAND_KHR) err=0x%x\n", eglGetError());
        wl_egl_window_destroy(egl_window);
        close_window(&w);
        return 2;
    }
    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        fprintf(stderr, "ERROR eglInitialize err=0x%x\n", eglGetError());
        wl_egl_window_destroy(egl_window);
        close_window(&w);
        return 2;
    }
    printf("EGL_VERSION=%d.%d vendor=%s\n", major, minor, eglQueryString(display, EGL_VENDOR));
    printf("EGL_CLIENT_APIS=%s\n", eglQueryString(display, EGL_CLIENT_APIS));
    printf("EGL_EXTENSIONS=%s\n", eglQueryString(display, EGL_EXTENSIONS));

    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE
    };
    EGLConfig config = NULL; EGLint num_configs = 0;
    if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig err=0x%x\n", eglGetError());
        eglTerminate(display); wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }
    const EGLint ctx_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3, EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE
    };
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx_attribs);
    if (context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext ES3 err=0x%x\n", eglGetError());
        eglTerminate(display); wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }
    printf("CONTEXT_CLIENT=ES3\n");
    EGLSurface surface = eglCreateWindowSurface(display, config, (EGLNativeWindowType)egl_window, NULL);
    if (surface == EGL_NO_SURFACE) {
        fprintf(stderr, "ERROR eglCreateWindowSurface err=0x%x\n", eglGetError());
        eglDestroyContext(display, context); eglTerminate(display);
        wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        fprintf(stderr, "ERROR eglMakeCurrent err=0x%x\n", eglGetError());
        eglDestroySurface(display, surface); eglDestroyContext(display, context);
        eglTerminate(display); wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }

    printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\nGL_SHADING_LANGUAGE_VERSION=%s\n",
           glstr(GL_VENDOR), glstr(GL_RENDERER), glstr(GL_VERSION), glstr(GL_SHADING_LANGUAGE_VERSION));
    const char *renderer = glstr(GL_RENDERER);
    const char *vendor = glstr(GL_VENDOR);
    int result = 0;
    if (contains_ci(renderer, "llvmpipe") || contains_ci(renderer, "softpipe") ||
        contains_ci(renderer, "swrast") || contains_ci(vendor, "llvmpipe") || contains_ci(vendor, "software")) {
        fprintf(stderr, "ERROR software fallback detected\n");
        result = 3;
    } else if (!contains_ci(renderer, "zink") ||
               !(contains_ci(renderer, "radv") || contains_ci(renderer, "magellan"))) {
        fprintf(stderr, "ERROR RADV/Zink not verified in GL_RENDERER=%s\n", renderer);
        result = 4;
    } else {
        printf("RADV_PATH=verified (zink+radv/magellan in GL_RENDERER)\n");
    }

    EGLint surf_w = 0, surf_h = 0;
    eglQuerySurface(display, surface, EGL_WIDTH, &surf_w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &surf_h);
    printf("SURFACE_SIZE=%dx%d\n", surf_w, surf_h);

    GLuint program = 0, vs = 0, fs = 0, src_tex = 0, fbo_tex = 0, fbo = 0, vbo = 0, vao = 0;
    if (result == 0) {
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
        vs = compile_shader(GL_VERTEX_SHADER, vs_src);
        fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
        if (vs && fs) {
            program = glCreateProgram();
            glAttachShader(program, vs); glAttachShader(program, fs);
            glLinkProgram(program);
            GLint ok = 0;
            glGetProgramiv(program, GL_LINK_STATUS, &ok);
            if (!ok) {
                char log[2048]; GLsizei n = 0;
                glGetProgramInfoLog(program, sizeof(log), &n, log);
                fprintf(stderr, "ERROR program link log=%s\n", log);
                result = 6;
            }
        } else result = 6;
    }

    static uint8_t tex[TEX_W * TEX_H * 4];
    if (result == 0) {
        /* texture source 37x35 */
        for (uint32_t y = 0; y < TEX_H; y++)
            for (uint32_t x = 0; x < TEX_W; x++)
                pattern(x, y, &tex[(y * TEX_W + x) * 4]);
        FILE *tf = fopen(argv[1], "wb");
        if (!tf) { fprintf(stderr, "ERROR cannot open %s\n", argv[1]); result = 6; }
        else { fwrite(tex, 1, sizeof(tex), tf); fclose(tf); }
    }

    if (result == 0) {
        glGenTextures(1, &src_tex);
        glBindTexture(GL_TEXTURE_2D, src_tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TEX_W, TEX_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glGenTextures(1, &fbo_tex);
        glBindTexture(GL_TEXTURE_2D, fbo_tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, surf_w, surf_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "ERROR fbo incomplete status=0x%x\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));
            result = 6;
        }
    }

    if (result == 0) {
        static const float pos[] = { -1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f };
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(pos), pos, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
        glUseProgram(program);
        GLint texloc = glGetUniformLocation(program, "tex");
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, src_tex);
        glUniform1i(texloc, 0);

        /* passe 1: rendu dans le FBO (taille surface), readback deterministe */
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, surf_w, surf_h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glFinish();
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "ERROR glGetError=0x%x after FBO draw\n", err);
            result = 6;
        } else {
            uint8_t *pixels = malloc((size_t)surf_w * surf_h * 4);
            if (!pixels) { fprintf(stderr, "ERROR malloc readback\n"); result = 6; }
            else {
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, surf_w, surf_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                err = glGetError();
                if (err != GL_NO_ERROR) {
                    fprintf(stderr, "ERROR glGetError=0x%x after FBO readPixels\n", err);
                    result = 6;
                } else {
                    FILE *out = fopen(argv[2], "wb");
                    if (!out) { fprintf(stderr, "ERROR cannot open %s\n", argv[2]); result = 6; }
                    else { fwrite(pixels, 1, (size_t)surf_w * surf_h * 4, out); fclose(out); }
                    printf("READBACK written %dx%d\n", surf_w, surf_h);
                }
                free(pixels);
            }
        }
        /* passe 2: blit FBO -> framebuffer par defaut pour presentation */
        if (result == 0) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, surf_w, surf_h);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, fbo_tex);
            glUniform1i(texloc, 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glFinish();
            err = glGetError();
            if (err != GL_NO_ERROR) {
                fprintf(stderr, "ERROR glGetError=0x%x after blit draw\n", err);
                result = 6;
            }
        }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    }

    if (result == 0) {
        if (!request_frame(&w)) {
            fprintf(stderr, "ERROR wl_surface_frame request failed\n");
            result = 8;
        } else if (!eglSwapBuffers(display, surface)) {
            fprintf(stderr, "ERROR eglSwapBuffers err=0x%x\n", eglGetError());
            result = 7;
        } else {
            printf("SWAP eglSwapBuffers=success\n");
            if (!wait_frame(&w)) {
                fprintf(stderr, "ERROR frame callback not received\n");
                result = 8;
            } else {
                printf("PRESENT frame callback received, holding 10s for manual check\n");
                if (!observe_window(&w, 10000)) {
                    fprintf(stderr, "ERROR observe/hold failed\n");
                    result = 8;
                } else {
                    printf("HOLD complete closed=%d\n", (int)w.closed);
                }
            }
        }
    }

    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (fbo_tex) glDeleteTextures(1, &fbo_tex);
    if (src_tex) glDeleteTextures(1, &src_tex);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (program) glDeleteProgram(program);
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);

    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface);
    eglDestroyContext(display, context);
    eglTerminate(display);
    wl_egl_window_destroy(egl_window);
    close_window(&w);
    printf("RUN success=%d\n", result == 0);
    return result;
}
