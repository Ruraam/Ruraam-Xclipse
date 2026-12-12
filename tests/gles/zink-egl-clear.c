/*
 * Z2 (prepare, NON EXECUTE sans autorisation distincte):
 * premier contact EGL surfaceless + Zink sur RADV Xclipse valide.
 *
 * - Selection ICD Vulkan exclusive par processus (env du lanceur:
 *   VK_DRIVER_FILES=<ICD RADV a38bd547>, MESA_LOADER_DRIVER_OVERRIDE=zink).
 * - Contexte OpenGL ES (3.0 prefere, 2.0 en repli consigne) sur plateforme
 *   EGL surfaceless, pbuffer 64x64, clear deterministe 12 34 56 FF,
 *   glReadPixels, comparaison exacte des 4096 pixels.
 * - Refus (sorties distinctes) si fallback logiciel detecte dans
 *   GL_RENDERER/GL_VENDOR, ou si la chaine Zink/RADV Xclipse n'y figure pas:
 *   aucun rendu n'est alors tente.
 * - Destruction propre contexte/surface/display sur tous les chemins.
 * Usage: zink-egl-clear <pixels.rgba>
 * Codes: 0=success 2=EGLinit/config/ctx 3=fallback logiciel 4=RADV non verifie
 *        5=pixels differents 6=erreur GL 64=usage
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

static int contains_ci(const char *s, const char *needle) {
    return s && strcasestr(s, needle) != NULL;
}

static const char *glstr(GLenum name) {
    const unsigned char *s = glGetString(name);
    return s ? (const char *)s : "(null)";
}

static void print_gl_strings(void) {
    printf("GL_VENDOR=%s\n", glstr(GL_VENDOR));
    printf("GL_RENDERER=%s\n", glstr(GL_RENDERER));
    printf("GL_VERSION=%s\n", glstr(GL_VERSION));
    printf("GL_SHADING_LANGUAGE_VERSION=%s\n", glstr(GL_SHADING_LANGUAGE_VERSION));
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <pixels.rgba>\n", argv[0]);
        return 64;
    }

    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,
                                               EGL_DEFAULT_DISPLAY, NULL);
    if (display == EGL_NO_DISPLAY) {
        display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }
    if (display == EGL_NO_DISPLAY) {
        fprintf(stderr, "ERROR eglGetPlatformDisplay/EGL_NO_DISPLAY err=0x%x\n", eglGetError());
        return 2;
    }

    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        fprintf(stderr, "ERROR eglInitialize err=0x%x\n", eglGetError());
        return 2;
    }
    printf("EGL_VERSION=%d.%d vendor=%s\n", major, minor,
           eglQueryString(display, EGL_VENDOR));
    printf("EGL_EXTENSIONS=%s\n", eglQueryString(display, EGL_EXTENSIONS));
    printf("EGL_CLIENT_APIS=%s\n", eglQueryString(display, EGL_CLIENT_APIS));

    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_NONE
    };
    EGLConfig config = NULL;
    EGLint num_configs = 0;
    if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig err=0x%x\n", eglGetError());
        eglTerminate(display);
        return 2;
    }

    EGLContext context = EGL_NO_CONTEXT;
    struct { EGLint major; const char *label; } tries[] = { {3, "ES3"}, {2, "ES2"} };
    for (size_t i = 0; i < sizeof(tries) / sizeof(tries[0]) && context == EGL_NO_CONTEXT; i++) {
        const EGLint ctx_attribs[] = {
            EGL_CONTEXT_CLIENT_VERSION, tries[i].major,
            EGL_CONTEXT_MAJOR_VERSION, tries[i].major,
            EGL_CONTEXT_MINOR_VERSION, 0,
            EGL_NONE
        };
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx_attribs);
        if (context != EGL_NO_CONTEXT) {
            printf("CONTEXT_CLIENT=%s\n", tries[i].label);
        }
    }
    if (context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext err=0x%x\n", eglGetError());
        eglTerminate(display);
        return 2;
    }

    const EGLint pbuffer_attribs[] = { EGL_WIDTH, 64, EGL_HEIGHT, 64, EGL_NONE };
    EGLSurface surface = eglCreatePbufferSurface(display, config, pbuffer_attribs);
    if (surface == EGL_NO_SURFACE) {
        fprintf(stderr, "ERROR eglCreatePbufferSurface err=0x%x\n", eglGetError());
        eglDestroyContext(display, context);
        eglTerminate(display);
        return 2;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        fprintf(stderr, "ERROR eglMakeCurrent err=0x%x\n", eglGetError());
        eglDestroySurface(display, surface);
        eglDestroyContext(display, context);
        eglTerminate(display);
        return 2;
    }

    print_gl_strings();
    const char *renderer = glstr(GL_RENDERER);
    const char *vendor = glstr(GL_VENDOR);

    int result = 0;
    if (contains_ci(renderer, "llvmpipe") || contains_ci(renderer, "softpipe") ||
        contains_ci(renderer, "swrast") || contains_ci(vendor, "llvmpipe") ||
        contains_ci(vendor, "software")) {
        fprintf(stderr, "ERROR software fallback detected renderer=%s vendor=%s\n", renderer, vendor);
        result = 3;
    } else if (!contains_ci(renderer, "zink") ||
               !(contains_ci(renderer, "radv") || contains_ci(renderer, "magellan"))) {
        /* Preuve du chemin materiel: Zink annonce le device Vulkan sous-jacent,
         * attendu ici "Zink Vulkan 1.4.x on ... RADV MAGELLAN CARL ...". */
        fprintf(stderr, "ERROR RADV/Zink not verified in GL_RENDERER=%s\n", renderer);
        result = 4;
    } else {
        printf("RADV_PATH=verified (zink+radv/magellan in GL_RENDERER)\n");
        /* Rendu borne: un seul clear + finish + readback, aucune boucle. */
        glClearColor((float)0x12 / 255.0f, (float)0x34 / 255.0f,
                     (float)0x56 / 255.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glFinish();
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "ERROR glGetError=0x%x after clear\n", err);
            result = 6;
        } else {
            static uint8_t pixels[64 * 64 * 4];
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            err = glGetError();
            if (err != GL_NO_ERROR) {
                fprintf(stderr, "ERROR glGetError=0x%x after readPixels\n", err);
                result = 6;
            } else {
                FILE *out = fopen(argv[1], "wb");
                if (!out) {
                    fprintf(stderr, "ERROR cannot open %s\n", argv[1]);
                    result = 6;
                } else {
                    fwrite(pixels, 1, sizeof(pixels), out);
                    fclose(out);
                }
                if (result == 0) {
                    static const uint8_t expected[4] = { 0x12, 0x34, 0x56, 0xFF };
                    uint32_t mismatch = 0;
                    for (uint32_t i = 0; i < 64 * 64; i++) {
                        if (memcmp(&pixels[i * 4], expected, 4) != 0) {
                            if (mismatch == 0) {
                                printf("FIRST_MISMATCH pixel=%u got=%02x %02x %02x %02x\n", i,
                                       pixels[i * 4], pixels[i * 4 + 1],
                                       pixels[i * 4 + 2], pixels[i * 4 + 3]);
                            }
                            mismatch++;
                        }
                    }
                    printf("VERIFY pixels=4096 mismatch=%u\n", mismatch);
                    result = (mismatch == 0) ? 0 : 5;
                }
            }
        }
    }

    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface);
    eglDestroyContext(display, context);
    eglTerminate(display);
    printf("RUN success=%d\n", result == 0);
    return result;
}
