/*
 * Z4-B1 (execution unique bornee par run-z4b1-multiframe.sh, GO proprietaire):
 * 120 images animees (decalage texture +1 texel/frame), readback FBO par
 * frame, eglSwapBuffers + frame callback par frame, pacing 33 ms max.
 * (Base Z4-A/C2 ci-dessous.) Origine Z4-A (execution unique bornee par run-z4a-present.sh, GO proprietaire):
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
#include <GL/gl.h>
#include <GL/glext.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <time.h>

static int64_t z4_milliseconds(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

#include "window.h"

enum { TEX_W = 37, TEX_H = 35 };

/* Signatures locales des points d'entree resolus par eglGetProcAddress
 * (les en-tetes systeme ne fournissent pas tous les typedefs PFN). */
typedef const unsigned char *(*ZGL_GETSTRING)(GLenum);
typedef GLenum (*ZGL_GETERROR)(void);
typedef void (*ZGL_CLEARCOLOR)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*ZGL_CLEAR)(GLbitfield);
typedef void (*ZGL_FINISH)(void);
typedef void (*ZGL_READPIXELS)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
typedef void (*ZGL_VIEWPORT)(GLint, GLint, GLsizei, GLsizei);
typedef void (*ZGL_PIXELSTOREI)(GLenum, GLint);
typedef void (*ZGL_GENFRAMEBUFFERS)(GLsizei, GLuint *);
typedef void (*ZGL_BINDFRAMEBUFFER)(GLenum, GLuint);
typedef void (*ZGL_DELETEFRAMEBUFFERS)(GLsizei, const GLuint *);
typedef void (*ZGL_FRAMEBUFFERTEXTURE2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef GLenum (*ZGL_CHECKFRAMEBUFFERSTATUS)(GLenum);
typedef void (*ZGL_GENTEXTURES)(GLsizei, GLuint *);
typedef void (*ZGL_BINDTEXTURE)(GLenum, GLuint);
typedef void (*ZGL_DELETETEXTURES)(GLsizei, const GLuint *);
typedef void (*ZGL_TEXIMAGE2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void (*ZGL_TEXPARAMETERI)(GLenum, GLenum, GLint);
typedef void (*ZGL_TEXSUBIMAGE2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
typedef void (*ZGL_GENVERTEXARRAYS)(GLsizei, GLuint *);
typedef void (*ZGL_BINDVERTEXARRAY)(GLuint);
typedef void (*ZGL_DELETEVERTEXARRAYS)(GLsizei, const GLuint *);
typedef void (*ZGL_GENBUFFERS)(GLsizei, GLuint *);
typedef void (*ZGL_BINDBUFFER)(GLenum, GLuint);
typedef void (*ZGL_DELETEBUFFERS)(GLsizei, const GLuint *);
typedef void (*ZGL_BUFFERDATA)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void (*ZGL_ENABLEVERTEXATTRIBARRAY)(GLuint);
typedef void (*ZGL_VERTEXATTRIBPOINTER)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef void (*ZGL_DRAWARRAYS)(GLenum, GLint, GLsizei);
typedef GLuint (*ZGL_CREATESHADER)(GLenum);
typedef void (*ZGL_SHADERSOURCE)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void (*ZGL_COMPILESHADER)(GLuint);
typedef void (*ZGL_GETSHADERIV)(GLuint, GLenum, GLint *);
typedef void (*ZGL_GETSHADERINFOLOG)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (*ZGL_DELETESHADER)(GLuint);
typedef GLuint (*ZGL_CREATEPROGRAM)(void);
typedef void (*ZGL_ATTACHSHADER)(GLuint, GLuint);
typedef void (*ZGL_LINKPROGRAM)(GLuint);
typedef void (*ZGL_GETPROGRAMIV)(GLuint, GLenum, GLint *);
typedef void (*ZGL_GETPROGRAMINFOLOG)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void (*ZGL_USEPROGRAM)(GLuint);
typedef void (*ZGL_DELETEPROGRAM)(GLuint);
typedef GLint (*ZGL_GETUNIFORMLOCATION)(GLuint, const GLchar *);
typedef void (*ZGL_UNIFORM1I)(GLint, GLint);
typedef void (*ZGL_ACTIVETEXTURE)(GLenum);

#define RURAAM_GL_ENTRYPOINTS(X) \
    X(pglGetString, ZGL_GETSTRING, "glGetString") \
    X(pglGetError, ZGL_GETERROR, "glGetError") \
    X(pglClearColor, ZGL_CLEARCOLOR, "glClearColor") \
    X(pglClear, ZGL_CLEAR, "glClear") \
    X(pglFinish, ZGL_FINISH, "glFinish") \
    X(pglReadPixels, ZGL_READPIXELS, "glReadPixels") \
    X(pglViewport, ZGL_VIEWPORT, "glViewport") \
    X(pglPixelStorei, ZGL_PIXELSTOREI, "glPixelStorei") \
    X(pglGenFramebuffers, ZGL_GENFRAMEBUFFERS, "glGenFramebuffers") \
    X(pglBindFramebuffer, ZGL_BINDFRAMEBUFFER, "glBindFramebuffer") \
    X(pglDeleteFramebuffers, ZGL_DELETEFRAMEBUFFERS, "glDeleteFramebuffers") \
    X(pglFramebufferTexture2D, ZGL_FRAMEBUFFERTEXTURE2D, "glFramebufferTexture2D") \
    X(pglCheckFramebufferStatus, ZGL_CHECKFRAMEBUFFERSTATUS, "glCheckFramebufferStatus") \
    X(pglGenTextures, ZGL_GENTEXTURES, "glGenTextures") \
    X(pglBindTexture, ZGL_BINDTEXTURE, "glBindTexture") \
    X(pglDeleteTextures, ZGL_DELETETEXTURES, "glDeleteTextures") \
    X(pglTexImage2D, ZGL_TEXIMAGE2D, "glTexImage2D") \
    X(pglTexParameteri, ZGL_TEXPARAMETERI, "glTexParameteri") \
    X(pglTexSubImage2D, ZGL_TEXSUBIMAGE2D, "glTexSubImage2D") \
    X(pglGenVertexArrays, ZGL_GENVERTEXARRAYS, "glGenVertexArrays") \
    X(pglBindVertexArray, ZGL_BINDVERTEXARRAY, "glBindVertexArray") \
    X(pglDeleteVertexArrays, ZGL_DELETEVERTEXARRAYS, "glDeleteVertexArrays") \
    X(pglGenBuffers, ZGL_GENBUFFERS, "glGenBuffers") \
    X(pglBindBuffer, ZGL_BINDBUFFER, "glBindBuffer") \
    X(pglDeleteBuffers, ZGL_DELETEBUFFERS, "glDeleteBuffers") \
    X(pglBufferData, ZGL_BUFFERDATA, "glBufferData") \
    X(pglEnableVertexAttribArray, ZGL_ENABLEVERTEXATTRIBARRAY, "glEnableVertexAttribArray") \
    X(pglVertexAttribPointer, ZGL_VERTEXATTRIBPOINTER, "glVertexAttribPointer") \
    X(pglDrawArrays, ZGL_DRAWARRAYS, "glDrawArrays") \
    X(pglCreateShader, ZGL_CREATESHADER, "glCreateShader") \
    X(pglShaderSource, ZGL_SHADERSOURCE, "glShaderSource") \
    X(pglCompileShader, ZGL_COMPILESHADER, "glCompileShader") \
    X(pglGetShaderiv, ZGL_GETSHADERIV, "glGetShaderiv") \
    X(pglGetShaderInfoLog, ZGL_GETSHADERINFOLOG, "glGetShaderInfoLog") \
    X(pglDeleteShader, ZGL_DELETESHADER, "glDeleteShader") \
    X(pglCreateProgram, ZGL_CREATEPROGRAM, "glCreateProgram") \
    X(pglAttachShader, ZGL_ATTACHSHADER, "glAttachShader") \
    X(pglLinkProgram, ZGL_LINKPROGRAM, "glLinkProgram") \
    X(pglGetProgramiv, ZGL_GETPROGRAMIV, "glGetProgramiv") \
    X(pglGetProgramInfoLog, ZGL_GETPROGRAMINFOLOG, "glGetProgramInfoLog") \
    X(pglUseProgram, ZGL_USEPROGRAM, "glUseProgram") \
    X(pglDeleteProgram, ZGL_DELETEPROGRAM, "glDeleteProgram") \
    X(pglGetUniformLocation, ZGL_GETUNIFORMLOCATION, "glGetUniformLocation") \
    X(pglUniform1i, ZGL_UNIFORM1I, "glUniform1i") \
    X(pglActiveTexture, ZGL_ACTIVETEXTURE, "glActiveTexture")

#define DECLARE_GL_PTR(var, type, name) static type var;
RURAAM_GL_ENTRYPOINTS(DECLARE_GL_PTR)
#undef DECLARE_GL_PTR


/* Z5-PRESENT-FINAL: resolution + verification + comptage depuis la
 * source unique RURAAM_GL_ENTRYPOINTS (plus aucun compteur code en dur). */
static void *resolve(const char *name);
static int resolve_all_entrypoints(void) {
    int n_ok = 0, n_tot = 0;
#define COUNT_ONE(var, type, name) do { (void)var; (void)name; n_tot++; } while (0);
    RURAAM_GL_ENTRYPOINTS(COUNT_ONE)
#undef COUNT_ONE
#define RESOLVE_ONE(var, type, name) do { \
        (var) = (type)(void *)resolve(name); \
        if (!(var)) { printf("VERIFYPTR FAIL %s=NULL\n", name); fflush(stdout); return 6; } \
        n_ok++; \
    } while (0);
    RURAAM_GL_ENTRYPOINTS(RESOLVE_ONE)
#undef RESOLVE_ONE
    printf("VERIFYPTRS nonnull=%d/%d\n", n_ok, n_tot);
    fflush(stdout);
    return (n_ok == n_tot) ? 0 : 6;
}

static void *resolve(const char *name) {
    void *p = (void *)eglGetProcAddress(name);
    if (!p) fprintf(stderr, "ERROR eglGetProcAddress(%s) returned NULL\n", name);
    return p;
}
static void rstep(const char *label) {
    printf("RSTEP %s\n", label);
    fflush(stdout);
    fprintf(stderr, "RSTEP %s\n", label);
    fflush(stderr);
}
static const char *glstr(GLenum name) {
    const unsigned char *s = pglGetString(name);
    return s ? (const char *)s : "(null)";
}
static int contains_ci(const char *s, const char *needle) {
    return s && strcasestr(s, needle) != NULL;
}
static GLuint compile_shader(GLenum type, const char *src) {
    GLuint sh = pglCreateShader(type);
    pglShaderSource(sh, 1, &src, NULL);
    pglCompileShader(sh);
    GLint ok = 0;
    pglGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        pglGetShaderInfoLog(sh, sizeof(log), &n, log);
        fprintf(stderr, "ERROR shader compile type=0x%x log=%s\n", type, log);
        pglDeleteShader(sh);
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
    int nframes_max = 120;
    int hold_ms = 0;
    if (argc >= 4) {
        nframes_max = atoi(argv[3]);
        if (nframes_max < 1 || nframes_max > 120) {
            fprintf(stderr, "ERROR nframes out of range 1..120: %s\n", argv[3]);
            return 64;
        }
    }
    if (argc >= 5) {
        hold_ms = atoi(argv[4]);
        if (hold_ms < 0 || hold_ms > 30000) {
            fprintf(stderr, "ERROR hold_ms out of range 0..30000: %s\n", argv[4]);
            return 64;
        }
    }
    if (argc < 3 || argc > 5) {
        fprintf(stderr, "usage: %s <frame_dir> <texture.rgba> [nframes]\n", argv[0]);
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

    {
        EGLBoolean bok = eglBindAPI(EGL_OPENGL_API);
        printf("BINDAPI_OPENGL ok=%d err=0x%x\n", (int)bok, eglGetError());
        fflush(stdout);
        if (!bok) { eglTerminate(display); close_window(&w); printf("RUN success=0 stage=bindapi\n"); return 2; }
    }
    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE
    };
    EGLConfig config = NULL; EGLint num_configs = 0;
    if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig err=0x%x\n", eglGetError());
        eglTerminate(display); wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }
    const EGLint core33_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, core33_attribs);
    if (context != EGL_NO_CONTEXT) {
        printf("CONTEXT_REQUEST=core33 (attributs EGL standards, aucune version forcee)\n");
    } else {
        printf("CONTEXT_REQUEST=core33 failed err=0x%x, retrying default context\n", eglGetError());
        const EGLint default_attribs[] = { EGL_NONE };
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, default_attribs);
        if (context != EGL_NO_CONTEXT) printf("CONTEXT_REQUEST=default (repli consigne)\n");
    }
    if (context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext ES3 err=0x%x\n", eglGetError());
        eglTerminate(display); wl_egl_window_destroy(egl_window); close_window(&w); return 2;
    }
    printf("CONTEXT_CLIENT=core/default (voir CONTEXT_REQUEST ci-dessus)\n");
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

rstep("before resolve block");
    {
        int rrc = resolve_all_entrypoints();
        if (rrc) return rrc;
    }
    printf("RESOLVE-EARLY glGetString=%p\n", (void *)pglGetString); fflush(stdout);
    rstep("after resolve block");
    printf("ENTRYPOINTS all resolved via eglGetProcAddress\n");
    fflush(stdout);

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
            "#version 330 core\n"
            "layout(location = 0) in vec2 pos;\n"
            "out vec2 uv;\n"
            "void main() { uv = 0.5 * pos + 0.5; gl_Position = vec4(pos, 0.0, 1.0); }\n";
        static const char *fs_src =
            "#version 330 core\n"
            "precision mediump float;\n"
            "in vec2 uv;\n"
            "uniform sampler2D tex;\n"
            "out vec4 fragColor;\n"
            "void main() { fragColor = texture(tex, uv); }\n";
        vs = compile_shader(GL_VERTEX_SHADER, vs_src);
        fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
        if (vs && fs) {
            program = pglCreateProgram();
            pglAttachShader(program, vs); pglAttachShader(program, fs);
            pglLinkProgram(program);
            GLint ok = 0;
            pglGetProgramiv(program, GL_LINK_STATUS, &ok);
            if (!ok) {
                char log[2048]; GLsizei n = 0;
                pglGetProgramInfoLog(program, sizeof(log), &n, log);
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
        FILE *tf = fopen(argv[2], "wb");
        if (!tf) { fprintf(stderr, "ERROR cannot open %s\n", argv[2]); result = 6; }
        else { fwrite(tex, 1, sizeof(tex), tf); fclose(tf); }
    }

    if (result == 0) {
        pglGenTextures(1, &src_tex);
        pglBindTexture(GL_TEXTURE_2D, src_tex);
        pglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        pglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TEX_W, TEX_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); /* Z4-B-FIX: decalage cote CPU */
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        pglGenTextures(1, &fbo_tex);
        pglBindTexture(GL_TEXTURE_2D, fbo_tex);
        pglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, surf_w, surf_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        pglGenFramebuffers(1, &fbo);
        pglBindFramebuffer(GL_FRAMEBUFFER, fbo);
        pglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex, 0);
        if (pglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "ERROR fbo incomplete status=0x%x\n", pglCheckFramebufferStatus(GL_FRAMEBUFFER));
            result = 6;
        }
    }

    if (result == 0) {
        static const float pos[] = { -1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f };
        pglGenVertexArrays(1, &vao);
        pglBindVertexArray(vao);
        pglGenBuffers(1, &vbo);
        pglBindBuffer(GL_ARRAY_BUFFER, vbo);
        pglBufferData(GL_ARRAY_BUFFER, sizeof(pos), pos, GL_STATIC_DRAW);
        pglEnableVertexAttribArray(0);
        pglVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
        pglUseProgram(program);
        GLint texloc = pglGetUniformLocation(program, "tex");
        pglActiveTexture(GL_TEXTURE0);
        pglBindTexture(GL_TEXTURE_2D, src_tex);
        pglUniform1i(texloc, 0);

        /* Z4-B1: boucle 120 frames, decalage texture +1 texel/frame. */
        {
            (void)texloc;
            uint8_t *pixels = malloc((size_t)surf_w * surf_h * 4);
            if (!pixels) { fprintf(stderr, "ERROR malloc readback\n"); result = 6; }
            for (int frame = 0; frame < nframes_max && result == 0; frame++) {
                const int64_t frame_start = z4_milliseconds();
                char frame_path[512];
                snprintf(frame_path, sizeof(frame_path), "%s/frame-%03d.rgba", argv[1], frame);
                /* Z4-B-FIX: decalage des texels cote CPU (aucun fract() shader):
                 * upload[y][x] = pattern((x+frame)%37, y), echantillonnage plain. */
                {
                    static uint8_t shifted[TEX_W * TEX_H * 4];
                    for (uint32_t y = 0; y < TEX_H; y++)
                        for (uint32_t x = 0; x < TEX_W; x++)
                            pattern((x + frame) % TEX_W, y, &shifted[(y * TEX_W + x) * 4]);
                    pglBindTexture(GL_TEXTURE_2D, src_tex);
                    pglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                    pglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TEX_W, TEX_H, GL_RGBA, GL_UNSIGNED_BYTE, shifted);
                    GLenum terr = pglGetError();
                    if (terr != GL_NO_ERROR) {
                        fprintf(stderr, "ERROR glGetError=0x%x after TexSubImage frame=%d\n", terr, frame);
                        result = 6; break;
                    }
                }
                /* passe 1: FBO + readback */
                pglBindFramebuffer(GL_FRAMEBUFFER, fbo);
                pglViewport(0, 0, surf_w, surf_h);
                pglActiveTexture(GL_TEXTURE0);
                pglBindTexture(GL_TEXTURE_2D, src_tex);
                pglUniform1i(texloc, 0);
                pglClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                pglClear(GL_COLOR_BUFFER_BIT);
                pglDrawArrays(GL_TRIANGLES, 0, 3);
                pglFinish();
                GLenum err = pglGetError();
                if (err != GL_NO_ERROR) {
                    fprintf(stderr, "ERROR glGetError=0x%x after FBO draw frame=%d\n", err, frame);
                    result = 6; break;
                }
                pglPixelStorei(GL_PACK_ALIGNMENT, 1);
                pglReadPixels(0, 0, surf_w, surf_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                err = pglGetError();
                if (err != GL_NO_ERROR) {
                    fprintf(stderr, "ERROR glGetError=0x%x after readPixels frame=%d\n", err, frame);
                    result = 6; break;
                }
                FILE *out = fopen(frame_path, "wb");
                if (!out) { fprintf(stderr, "ERROR cannot open %s\n", frame_path); result = 6; break; }
                fwrite(pixels, 1, (size_t)surf_w * surf_h * 4, out); fclose(out);
                /* passe 2: blit vers le framebuffer par defaut */
                pglBindFramebuffer(GL_FRAMEBUFFER, 0);
                pglViewport(0, 0, surf_w, surf_h);
                pglBindTexture(GL_TEXTURE_2D, fbo_tex);
                pglUniform1i(texloc, 0);
                pglDrawArrays(GL_TRIANGLES, 0, 3);
                pglFinish();
                err = pglGetError();
                if (err != GL_NO_ERROR) {
                    fprintf(stderr, "ERROR glGetError=0x%x after blit frame=%d\n", err, frame);
                    result = 6; break;
                }
                w.frame_done = false;
                if (!request_frame(&w)) {
                    fprintf(stderr, "ERROR wl_surface_frame request failed frame=%d\n", frame);
                    result = 8; break;
                }
                if (!eglSwapBuffers(display, surface)) {
                    fprintf(stderr, "ERROR eglSwapBuffers err=0x%x frame=%d\n", eglGetError(), frame);
                    result = 7; break;
                }
                if (!wait_frame(&w)) {
                    fprintf(stderr, "ERROR frame callback timeout frame=%d\n", frame);
                    result = 8; break;
                }
                printf("FRAME %d ok\n", frame);
                fflush(stdout);
                if (w.closed) {
                    fprintf(stderr, "ERROR window closed during frame=%d\n", frame);
                    result = 9; break;
                }
                const int64_t elapsed_ms = z4_milliseconds() - frame_start;
                if (elapsed_ms < 33) {
                    if (!observe_window(&w, (uint32_t)(33 - elapsed_ms))) {
                        fprintf(stderr, "ERROR pacing observe failed frame=%d\n", frame);
                        result = 8; break;
                    }
                    if (w.closed) {
                        fprintf(stderr, "ERROR window closed during pacing frame=%d\n", frame);
                        result = 9; break;
                    }
                }
            }
            free(pixels);
            if (result == 0) printf("MULTIFRAME %d frames presented\n", nframes_max);
        }
    }
    if (fbo) pglDeleteFramebuffers(1, &fbo);
    if (fbo_tex) pglDeleteTextures(1, &fbo_tex);
    if (src_tex) pglDeleteTextures(1, &src_tex);
    if (vbo) pglDeleteBuffers(1, &vbo);
    if (vao) pglDeleteVertexArrays(1, &vao);
    if (program) pglDeleteProgram(program);
    if (vs) pglDeleteShader(vs);
    if (fs) pglDeleteShader(fs);

    if (result == 0 && hold_ms > 0) {
        printf("HOLD presenting last frame for %d ms\n", hold_ms);
        fflush(stdout);
        if (!observe_window(&w, (uint32_t)hold_ms)) {
            fprintf(stderr, "ERROR observe/hold failed\n");
            result = 8;
        } else {
            printf("HOLD complete closed=%d\n", (int)w.closed);
            fflush(stdout);
            if (w.closed) result = 9;
        }
    }
    /* Z4-B-FIX nettoyage: annuler uniquement notre callback en attente
     * (jamais ceux internes Mesa/Kopper), puis destructions bornees
     * par le watchdog externe du lanceur, etapes logguees. */
    printf("CLEANUP stage=cancel-pending-frame-callback\n"); fflush(stdout);
    if (w.frame) { wl_callback_destroy(w.frame); w.frame = NULL; }
    printf("CLEANUP stage=make-no-current\n"); fflush(stdout);
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    printf("CLEANUP stage=destroy-surface\n"); fflush(stdout);
    eglDestroySurface(display, surface);
    eglDestroyContext(display, context);
    eglTerminate(display);
    wl_egl_window_destroy(egl_window);
    close_window(&w);
    printf("RUN success=%d\n", result == 0);
    return result;
}
