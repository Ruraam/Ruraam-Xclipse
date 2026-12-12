/*
 * Z3-A (prepare, execution unique bornee par run-z3a-triangle.sh):
 * pipeline graphique OpenGL ES materiel hors ecran via Zink/RADV.
 * Vertex/fragment shaders GLSL ES 3.00 complies a l'execution, VBO+VAO,
 * triangle deterministe 128x128 (sommets NDC de la sonde Vulkan baseline,
 * couleur E0 68 2F FF sur fond 10 24 38 FF), readback glReadPixels.
 * Refus avant rendu si fallback logiciel ou si Zink/RADV non verifies
 * dans GL_RENDERER. La comparaison pixel exacte est faite hors GL
 * (verify_triangle.py) sur le fichier brut conserve.
 * Codes: 0=ok 2=EGLinit 3=fallback 4=RADV non verifie 6=GL/shader 64=usage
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

#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif

enum { W = 128, H = 128 };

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

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <triangle.rgba>\n", argv[0]);
        return 64;
    }
    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,
                                               EGL_DEFAULT_DISPLAY, NULL);
    if (display == EGL_NO_DISPLAY) display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) { fprintf(stderr, "ERROR no EGL display err=0x%x\n", eglGetError()); return 2; }
    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) { fprintf(stderr, "ERROR eglInitialize err=0x%x\n", eglGetError()); return 2; }
    printf("EGL_VERSION=%d.%d vendor=%s\n", major, minor, eglQueryString(display, EGL_VENDOR));
    printf("EGL_CLIENT_APIS=%s\n", eglQueryString(display, EGL_CLIENT_APIS));

    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE
    };
    EGLConfig config = NULL; EGLint num_configs = 0;
    if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig err=0x%x\n", eglGetError()); eglTerminate(display); return 2;
    }
    const EGLint ctx_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3, EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE
    };
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx_attribs);
    if (context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext ES3 err=0x%x\n", eglGetError());
        eglTerminate(display); return 2;
    }
    printf("CONTEXT_CLIENT=ES3\n");
    const EGLint pbuffer_attribs[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
    EGLSurface surface = eglCreatePbufferSurface(display, config, pbuffer_attribs);
    if (surface == EGL_NO_SURFACE) {
        fprintf(stderr, "ERROR eglCreatePbufferSurface err=0x%x\n", eglGetError());
        eglDestroyContext(display, context); eglTerminate(display); return 2;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        fprintf(stderr, "ERROR eglMakeCurrent err=0x%x\n", eglGetError());
        eglDestroySurface(display, surface); eglDestroyContext(display, context); eglTerminate(display); return 2;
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
        static const char *vs_src =
            "#version 300 es\n"
            "layout(location = 0) in vec2 pos;\n"
            "void main() { gl_Position = vec4(pos, 0.0, 1.0); }\n";
        static const char *fs_src =
            "#version 300 es\n"
            "precision mediump float;\n"
            "out vec4 fragColor;\n"
            "void main() { fragColor = vec4(224.0/255.0, 104.0/255.0, 47.0/255.0, 1.0); }\n";
        GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src);
        GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
        GLuint program = 0;
        if (vs && fs) {
            program = glCreateProgram();
            glAttachShader(program, vs);
            glAttachShader(program, fs);
            glLinkProgram(program);
            GLint ok = 0;
            glGetProgramiv(program, GL_LINK_STATUS, &ok);
            if (!ok) {
                char log[2048]; GLsizei n = 0;
                glGetProgramInfoLog(program, sizeof(log), &n, log);
                fprintf(stderr, "ERROR program link log=%s\n", log);
                result = 6;
            }
        } else {
            result = 6;
        }
        if (result == 0) {
            /* VBO: sommets NDC de la sonde Vulkan baseline (-0.75,-0.75)(0.75,-0.75)(0,0.75) */
            static const float verts[] = { -0.75f, -0.75f, 0.75f, -0.75f, 0.0f, 0.75f };
            GLuint vbo = 0, vao = 0;
            glGenVertexArrays(1, &vao);
            glBindVertexArray(vao);
            glGenBuffers(1, &vbo);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
            glUseProgram(program);
            glViewport(0, 0, W, H);
            glClearColor(16.0f / 255.0f, 36.0f / 255.0f, 56.0f / 255.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glFinish();
            GLenum err = glGetError();
            if (err != GL_NO_ERROR) {
                fprintf(stderr, "ERROR glGetError=0x%x after draw\n", err);
                result = 6;
            } else {
                static uint8_t pixels[W * H * 4];
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                err = glGetError();
                if (err != GL_NO_ERROR) {
                    fprintf(stderr, "ERROR glGetError=0x%x after readPixels\n", err);
                    result = 6;
                } else {
                    FILE *out = fopen(argv[1], "wb");
                    if (!out) { fprintf(stderr, "ERROR cannot open %s\n", argv[1]); result = 6; }
                    else { fwrite(pixels, 1, sizeof(pixels), out); fclose(out); }
                }
            }
            glDeleteBuffers(1, &vbo);
            glDeleteVertexArrays(1, &vao);
            glDeleteProgram(program);
        }
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
    }

    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface);
    eglDestroyContext(display, context);
    eglTerminate(display);
    printf("RUN success=%d\n", result == 0);
    return result;
}
