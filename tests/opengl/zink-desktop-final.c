/*
 * Z5-A (execution unique bornee, GO Z4-LIFECYCLE/Z5 conditionnel):
 * OpenGL Desktop hors ecran via EGL surfaceless + Zink/RADV.
 * Aucune version forcee par variable d'environnement: tentative de
 * contexte Core 3.3 via attributs EGL standards, repli consigne sur
 * contexte par defaut, version reellement obtenue toujours affichee.
 * Points d'entree GL resolus uniquement via eglGetProcAddress
 * (aucun lien libGL). Rendu texture 37x35 nearest x4 -> 148x140,
 * readback compare hors processus a la reference baseline.
 * Codes: 0=ok 2=EGLinit/config/ctx 3=fallback 4=RADV non verifie
 *        5=version insuffisante (<3.0) 6=GL/entrypoints 64=usage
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

#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif

enum { TEX_W = 37, TEX_H = 35, SCALE = 4, W = TEX_W * SCALE, H = TEX_H * SCALE };

static int contains_ci(const char *s, const char *needle) {
    return s && strcasestr(s, needle) != NULL;
}
static void *resolve(const char *name) {
    void *p = (void *)eglGetProcAddress(name);
    if (!p) fprintf(stderr, "ERROR eglGetProcAddress(%s) returned NULL\n", name);
    return p;
}
#define RESOLVE(var, TYPE, NAME) do { \
        (var) = (TYPE)(void *)resolve(NAME); \
        if (!(var)) return 6; \
    } while (0)

/* pointeurs resolus dans main (assignes une fois) */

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

static ZGL_GETSTRING pglGetString;
static ZGL_GETERROR pglGetError;
static ZGL_CLEARCOLOR pglClearColor;
static ZGL_CLEAR pglClear;
static ZGL_FINISH pglFinish;
static ZGL_READPIXELS pglReadPixels;
static ZGL_VIEWPORT pglViewport;
static ZGL_PIXELSTOREI pglPixelStorei;
static ZGL_GENFRAMEBUFFERS pglGenFramebuffers;
static ZGL_BINDFRAMEBUFFER pglBindFramebuffer;
static ZGL_DELETEFRAMEBUFFERS pglDeleteFramebuffers;
static ZGL_FRAMEBUFFERTEXTURE2D pglFramebufferTexture2D;
static ZGL_CHECKFRAMEBUFFERSTATUS pglCheckFramebufferStatus;
static ZGL_GENTEXTURES pglGenTextures;
static ZGL_BINDTEXTURE pglBindTexture;
static ZGL_DELETETEXTURES pglDeleteTextures;
static ZGL_TEXIMAGE2D pglTexImage2D;
static ZGL_TEXPARAMETERI pglTexParameteri;
static ZGL_GENVERTEXARRAYS pglGenVertexArrays;
static ZGL_BINDVERTEXARRAY pglBindVertexArray;
static ZGL_DELETEVERTEXARRAYS pglDeleteVertexArrays;
static ZGL_GENBUFFERS pglGenBuffers;
static ZGL_BINDBUFFER pglBindBuffer;
static ZGL_DELETEBUFFERS pglDeleteBuffers;
static ZGL_BUFFERDATA pglBufferData;
static ZGL_ENABLEVERTEXATTRIBARRAY pglEnableVertexAttribArray;
static ZGL_VERTEXATTRIBPOINTER pglVertexAttribPointer;
static ZGL_DRAWARRAYS pglDrawArrays;
static ZGL_CREATESHADER pglCreateShader;
static ZGL_SHADERSOURCE pglShaderSource;
static ZGL_COMPILESHADER pglCompileShader;
static ZGL_GETSHADERIV pglGetShaderiv;
static ZGL_GETSHADERINFOLOG pglGetShaderInfoLog;
static ZGL_DELETESHADER pglDeleteShader;
static ZGL_CREATEPROGRAM pglCreateProgram;
static ZGL_ATTACHSHADER pglAttachShader;
static ZGL_LINKPROGRAM pglLinkProgram;
static ZGL_GETPROGRAMIV pglGetProgramiv;
static ZGL_GETPROGRAMINFOLOG pglGetProgramInfoLog;
static ZGL_USEPROGRAM pglUseProgram;
static ZGL_DELETEPROGRAM pglDeleteProgram;
static ZGL_GETUNIFORMLOCATION pglGetUniformLocation;
static ZGL_UNIFORM1I pglUniform1i;
static ZGL_ACTIVETEXTURE pglActiveTexture;

static void rstep(const char *label) {
    printf("RSTEP %s\n", label);
    fflush(stdout);
    fprintf(stderr, "RSTEP %s\n", label);
    fflush(stderr);
}
/* Z5-STRING-DIAG: appel glGetString isole, adresse brute journalisee
 * AVANT tout dereferencement, marqueurs flushes a chaque frontiere. */
static const unsigned char *dump_gl_string_isolated(const char *label, GLenum name,
                                                    EGLContext ctx, EGLDisplay dpy,
                                                    ZGL_GETSTRING fn) {
    EGLContext cur_ctx = eglGetCurrentContext();
    EGLDisplay cur_dpy = eglGetCurrentDisplay();
    printf("STRDIAG %s fnptr=%p current_ctx=%p expected_ctx=%p current_dpy=%p expected_dpy=%p\n",
           label, (void *)fn, (void *)cur_ctx, (void *)ctx, (void *)cur_dpy, (void *)dpy);
    fflush(stdout);
    fprintf(stderr, "STRDIAG %s fnptr=%p\n", label, (void *)fn);
    fflush(stderr);
    rstep("STRDIAG before call");
    const unsigned char *raw = fn(name);
    printf("STRDIAG %s raw_return=%p (pas encore dereference)\n", label, (void *)raw);
    fflush(stdout);
    fprintf(stderr, "STRDIAG %s raw_return=%p\n", label, (void *)raw);
    fflush(stderr);
    rstep("STRDIAG after call (before NULL/error check)");
    if (!raw) {
        printf("STRDIAG %s RESULT=NULL\n", label);
        fflush(stdout);
        return NULL;
    }
    rstep("STRDIAG before content deref");
    printf("STRDIAG %s content=%s\n", label, (const char *)raw);
    fflush(stdout);
    fprintf(stderr, "STRDIAG %s content=%s\n", label, (const char *)raw);
    fflush(stderr);
    rstep("STRDIAG after content deref");
    return raw;
}
static void pattern_px(uint32_t x, uint32_t y, uint8_t rgba[4]) {
    rgba[0] = (uint8_t)(29 * x + 11 * y + 0x21);
    rgba[1] = (uint8_t)(7 * x + 43 * y + 0x6a);
    rgba[2] = (uint8_t)((17 * x) ^ (31 * y) ^ 0xa5);
    rgba[3] = (uint8_t)(0x80 + ((5 * x + 3 * y) & 0x7f));
}
/* Z5-SHADER-DIAG: compile_shader decomposee, chaque appel journalise
 * (arguments, pointeur de fonction, marqueurs flushes avant/apres,
 * contexte courant verifie, glGetError apres chaque appel). */
static GLuint compile_shader_diag(GLenum type, const char *src, const char *label,
                                  EGLContext expected_ctx) {
    char stage[160];
    EGLContext cur = eglGetCurrentContext();
    printf("SHADERDIAG %s pre-check current_ctx=%p expected_ctx=%p match=%d src_len=%zu fn_create=%p fn_source=%p fn_compile=%p fn_getiv=%p fn_log=%p fn_delete=%p\n",
           label, (void *)cur, (void *)expected_ctx, cur == expected_ctx, strlen(src),
           (void *)pglCreateShader, (void *)pglShaderSource, (void *)pglCompileShader,
           (void *)pglGetShaderiv, (void *)pglGetShaderInfoLog, (void *)pglDeleteShader);
    fflush(stdout); fprintf(stderr, "SHADERDIAG %s pre-check done\n", label); fflush(stderr);

    snprintf(stage, sizeof(stage), "SHADERDIAG %s before glCreateShader type=0x%x", label, type);
    rstep(stage);
    GLuint sh = pglCreateShader(type);
    snprintf(stage, sizeof(stage), "SHADERDIAG %s after glCreateShader id=%u", label, sh);
    rstep(stage);
    printf("SHADERDIAG %s glGetError after CreateShader=0x%x\n", label, pglGetError());
    fflush(stdout);

    snprintf(stage, sizeof(stage), "SHADERDIAG %s before glShaderSource id=%u count=1 lengths=NULL", label, sh);
    rstep(stage);
    pglShaderSource(sh, 1, &src, NULL);
    snprintf(stage, sizeof(stage), "SHADERDIAG %s after glShaderSource", label);
    rstep(stage);
    printf("SHADERDIAG %s glGetError after ShaderSource=0x%x\n", label, pglGetError());
    fflush(stdout);

    snprintf(stage, sizeof(stage), "SHADERDIAG %s before glCompileShader id=%u", label, sh);
    rstep(stage);
    pglCompileShader(sh);
    snprintf(stage, sizeof(stage), "SHADERDIAG %s after glCompileShader", label);
    rstep(stage);
    printf("SHADERDIAG %s glGetError after CompileShader=0x%x\n", label, pglGetError());
    fflush(stdout);

    GLint ok = 0;
    snprintf(stage, sizeof(stage), "SHADERDIAG %s before glGetShaderiv(COMPILE_STATUS) id=%u", label, sh);
    rstep(stage);
    pglGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    snprintf(stage, sizeof(stage), "SHADERDIAG %s after glGetShaderiv status=%d", label, (int)ok);
    rstep(stage);
    printf("SHADERDIAG %s glGetError after GetShaderiv=0x%x\n", label, pglGetError());
    fflush(stdout);

    if (!ok) {
        char log[2048];
        GLsizei n = 0;
        snprintf(stage, sizeof(stage), "SHADERDIAG %s before glGetShaderInfoLog id=%u", label, sh);
        rstep(stage);
        pglGetShaderInfoLog(sh, sizeof(log), &n, log);
        snprintf(stage, sizeof(stage), "SHADERDIAG %s after glGetShaderInfoLog", label);
        rstep(stage);
        fprintf(stderr, "ERROR shader compile %s type=0x%x log=%s\n", label, type, log);
        snprintf(stage, sizeof(stage), "SHADERDIAG %s before glDeleteShader id=%u", label, sh);
        rstep(stage);
        pglDeleteShader(sh);
        snprintf(stage, sizeof(stage), "SHADERDIAG %s after glDeleteShader", label);
        rstep(stage);
        return 0;
    }
    return sh;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <texture.rgba> <render.rgba>\n", argv[0]);
        return 64;
    }
    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,
                                               EGL_DEFAULT_DISPLAY, NULL);
    if (display == EGL_NO_DISPLAY) display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) { fprintf(stderr, "ERROR no display err=0x%x\n", eglGetError()); return 2; }
    EGLint major = 0, minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        fprintf(stderr, "ERROR eglInitialize err=0x%x\n", eglGetError());
        return 2;
    }
    printf("EGL_VERSION=%d.%d vendor=%s\n", major, minor, eglQueryString(display, EGL_VENDOR));
    printf("EGL_CLIENT_APIS=%s\n", eglQueryString(display, EGL_CLIENT_APIS));
    const char *apis = eglQueryString(display, EGL_CLIENT_APIS);
    if (!apis || !strstr(apis, "OpenGL")) {
        fprintf(stderr, "ERROR OpenGL not in EGL_CLIENT_APIS\n");
        eglTerminate(display);
        printf("RUN success=0 stage=client_apis\n");
        return 2;
    }
    if (!eglBindAPI(EGL_OPENGL_API)) {
        fprintf(stderr, "ERROR eglBindAPI(EGL_OPENGL_API) err=0x%x\n", eglGetError());
        eglTerminate(display);
        printf("RUN success=0 stage=bindapi\n");
        return 2;
    }
    printf("BINDAPI OpenGL=ok now=%s\n",
           eglQueryString(display, EGL_CLIENT_APIS) ? eglQueryString(display, EGL_CLIENT_APIS) : "?");

    const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE
    };
    EGLConfig config = NULL; EGLint num_configs = 0;
    if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "ERROR eglChooseConfig OPENGL_BIT err=0x%x num=%d\n", eglGetError(), (int)num_configs);
        eglTerminate(display);
        printf("RUN success=0 stage=chooseconfig\n");
        return 2;
    }
    printf("CONFIG_OPENGL chosen num=%d\n", (int)num_configs);

    EGLContext context = EGL_NO_CONTEXT;
    const EGLint core33_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, core33_attribs);
    if (context != EGL_NO_CONTEXT) {
        printf("CONTEXT_REQUEST=core33 (attributs EGL standards, aucune version forcee)\n");
    } else {
        printf("CONTEXT_REQUEST=core33 failed err=0x%x, retrying default context\n", eglGetError());
        const EGLint default_attribs[] = { EGL_NONE };
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, default_attribs);
        if (context != EGL_NO_CONTEXT) printf("CONTEXT_REQUEST=default (repli consigne)\n");
    }
    if (context == EGL_NO_CONTEXT) {
        fprintf(stderr, "ERROR eglCreateContext failed err=0x%x\n", eglGetError());
        eglTerminate(display);
        printf("RUN success=0 stage=createcontext\n");
        return 2;
    }
    const EGLint pbuffer_attribs[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
    EGLSurface surface = eglCreatePbufferSurface(display, config, pbuffer_attribs);
    if (surface == EGL_NO_SURFACE) {
        fprintf(stderr, "ERROR eglCreatePbufferSurface err=0x%x\n", eglGetError());
        eglDestroyContext(display, context); eglTerminate(display);
        printf("RUN success=0 stage=pbuffer\n");
        return 2;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        fprintf(stderr, "ERROR eglMakeCurrent err=0x%x\n", eglGetError());
        eglDestroySurface(display, surface); eglDestroyContext(display, context); eglTerminate(display);
        printf("RUN success=0 stage=makecurrent\n");
        return 2;
    }

    rstep("before resolve block");
    /* Resolution des points d'entree desktop via eglGetProcAddress uniquement. */
    RESOLVE(pglGetString, ZGL_GETSTRING, "glGetString");
    printf("RESOLVE-EARLY glGetString=%p\n", (void *)pglGetString); fflush(stdout);
    RESOLVE(pglGetError, ZGL_GETERROR, "glGetError");
    RESOLVE(pglClearColor, ZGL_CLEARCOLOR, "glClearColor");
    RESOLVE(pglClear, ZGL_CLEAR, "glClear");
    RESOLVE(pglFinish, ZGL_FINISH, "glFinish");
    RESOLVE(pglReadPixels, ZGL_READPIXELS, "glReadPixels");
    RESOLVE(pglViewport, ZGL_VIEWPORT, "glViewport");
    RESOLVE(pglPixelStorei, ZGL_PIXELSTOREI, "glPixelStorei");
    RESOLVE(pglGenFramebuffers, ZGL_GENFRAMEBUFFERS, "glGenFramebuffers");
    RESOLVE(pglBindFramebuffer, ZGL_BINDFRAMEBUFFER, "glBindFramebuffer");
    RESOLVE(pglDeleteFramebuffers, ZGL_DELETEFRAMEBUFFERS, "glDeleteFramebuffers");
    RESOLVE(pglFramebufferTexture2D, ZGL_FRAMEBUFFERTEXTURE2D, "glFramebufferTexture2D");
    RESOLVE(pglCheckFramebufferStatus, ZGL_CHECKFRAMEBUFFERSTATUS, "glCheckFramebufferStatus");
    RESOLVE(pglGenTextures, ZGL_GENTEXTURES, "glGenTextures");
    RESOLVE(pglBindTexture, ZGL_BINDTEXTURE, "glBindTexture");
    RESOLVE(pglDeleteTextures, ZGL_DELETETEXTURES, "glDeleteTextures");
    RESOLVE(pglTexImage2D, ZGL_TEXIMAGE2D, "glTexImage2D");
    RESOLVE(pglTexParameteri, ZGL_TEXPARAMETERI, "glTexParameteri");
    RESOLVE(pglGenVertexArrays, ZGL_GENVERTEXARRAYS, "glGenVertexArrays");
    RESOLVE(pglBindVertexArray, ZGL_BINDVERTEXARRAY, "glBindVertexArray");
    RESOLVE(pglDeleteVertexArrays, ZGL_DELETEVERTEXARRAYS, "glDeleteVertexArrays");
    RESOLVE(pglGenBuffers, ZGL_GENBUFFERS, "glGenBuffers");
    RESOLVE(pglBindBuffer, ZGL_BINDBUFFER, "glBindBuffer");
    RESOLVE(pglDeleteBuffers, ZGL_DELETEBUFFERS, "glDeleteBuffers");
    RESOLVE(pglBufferData, ZGL_BUFFERDATA, "glBufferData");
    RESOLVE(pglEnableVertexAttribArray, ZGL_ENABLEVERTEXATTRIBARRAY, "glEnableVertexAttribArray");
    RESOLVE(pglVertexAttribPointer, ZGL_VERTEXATTRIBPOINTER, "glVertexAttribPointer");
    RESOLVE(pglDrawArrays, ZGL_DRAWARRAYS, "glDrawArrays");
    RESOLVE(pglCreateShader, ZGL_CREATESHADER, "glCreateShader");
    RESOLVE(pglShaderSource, ZGL_SHADERSOURCE, "glShaderSource");
    RESOLVE(pglCompileShader, ZGL_COMPILESHADER, "glCompileShader");
    RESOLVE(pglGetShaderiv, ZGL_GETSHADERIV, "glGetShaderiv");
    RESOLVE(pglGetShaderInfoLog, ZGL_GETSHADERINFOLOG, "glGetShaderInfoLog");
    RESOLVE(pglDeleteShader, ZGL_DELETESHADER, "glDeleteShader");
    RESOLVE(pglCreateProgram, ZGL_CREATEPROGRAM, "glCreateProgram");
    RESOLVE(pglAttachShader, ZGL_ATTACHSHADER, "glAttachShader");
    RESOLVE(pglLinkProgram, ZGL_LINKPROGRAM, "glLinkProgram");
    RESOLVE(pglGetProgramiv, ZGL_GETPROGRAMIV, "glGetProgramiv");
    RESOLVE(pglGetProgramInfoLog, ZGL_GETPROGRAMINFOLOG, "glGetProgramInfoLog");
    RESOLVE(pglUseProgram, ZGL_USEPROGRAM, "glUseProgram");
    RESOLVE(pglDeleteProgram, ZGL_DELETEPROGRAM, "glDeleteProgram");
    RESOLVE(pglGetUniformLocation, ZGL_GETUNIFORMLOCATION, "glGetUniformLocation");
    RESOLVE(pglUniform1i, ZGL_UNIFORM1I, "glUniform1i");
    RESOLVE(pglActiveTexture, ZGL_ACTIVETEXTURE, "glActiveTexture");
    rstep("after resolve block");
    printf("ENTRYPOINTS all resolved via eglGetProcAddress\n");
    { int n_ok = 0;
    if (pglGetString) n_ok++; else printf("VERIFYPTR FAIL pglGetString=NULL\n");
    if (pglGetError) n_ok++; else printf("VERIFYPTR FAIL pglGetError=NULL\n");
    if (pglClearColor) n_ok++; else printf("VERIFYPTR FAIL pglClearColor=NULL\n");
    if (pglClear) n_ok++; else printf("VERIFYPTR FAIL pglClear=NULL\n");
    if (pglFinish) n_ok++; else printf("VERIFYPTR FAIL pglFinish=NULL\n");
    if (pglReadPixels) n_ok++; else printf("VERIFYPTR FAIL pglReadPixels=NULL\n");
    if (pglViewport) n_ok++; else printf("VERIFYPTR FAIL pglViewport=NULL\n");
    if (pglPixelStorei) n_ok++; else printf("VERIFYPTR FAIL pglPixelStorei=NULL\n");
    if (pglGenFramebuffers) n_ok++; else printf("VERIFYPTR FAIL pglGenFramebuffers=NULL\n");
    if (pglBindFramebuffer) n_ok++; else printf("VERIFYPTR FAIL pglBindFramebuffer=NULL\n");
    if (pglDeleteFramebuffers) n_ok++; else printf("VERIFYPTR FAIL pglDeleteFramebuffers=NULL\n");
    if (pglFramebufferTexture2D) n_ok++; else printf("VERIFYPTR FAIL pglFramebufferTexture2D=NULL\n");
    if (pglCheckFramebufferStatus) n_ok++; else printf("VERIFYPTR FAIL pglCheckFramebufferStatus=NULL\n");
    if (pglGenTextures) n_ok++; else printf("VERIFYPTR FAIL pglGenTextures=NULL\n");
    if (pglBindTexture) n_ok++; else printf("VERIFYPTR FAIL pglBindTexture=NULL\n");
    if (pglDeleteTextures) n_ok++; else printf("VERIFYPTR FAIL pglDeleteTextures=NULL\n");
    if (pglTexImage2D) n_ok++; else printf("VERIFYPTR FAIL pglTexImage2D=NULL\n");
    if (pglTexParameteri) n_ok++; else printf("VERIFYPTR FAIL pglTexParameteri=NULL\n");
    if (pglGenVertexArrays) n_ok++; else printf("VERIFYPTR FAIL pglGenVertexArrays=NULL\n");
    if (pglBindVertexArray) n_ok++; else printf("VERIFYPTR FAIL pglBindVertexArray=NULL\n");
    if (pglDeleteVertexArrays) n_ok++; else printf("VERIFYPTR FAIL pglDeleteVertexArrays=NULL\n");
    if (pglGenBuffers) n_ok++; else printf("VERIFYPTR FAIL pglGenBuffers=NULL\n");
    if (pglBindBuffer) n_ok++; else printf("VERIFYPTR FAIL pglBindBuffer=NULL\n");
    if (pglDeleteBuffers) n_ok++; else printf("VERIFYPTR FAIL pglDeleteBuffers=NULL\n");
    if (pglBufferData) n_ok++; else printf("VERIFYPTR FAIL pglBufferData=NULL\n");
    if (pglEnableVertexAttribArray) n_ok++; else printf("VERIFYPTR FAIL pglEnableVertexAttribArray=NULL\n");
    if (pglVertexAttribPointer) n_ok++; else printf("VERIFYPTR FAIL pglVertexAttribPointer=NULL\n");
    if (pglDrawArrays) n_ok++; else printf("VERIFYPTR FAIL pglDrawArrays=NULL\n");
    if (pglCreateShader) n_ok++; else printf("VERIFYPTR FAIL pglCreateShader=NULL\n");
    if (pglShaderSource) n_ok++; else printf("VERIFYPTR FAIL pglShaderSource=NULL\n");
    if (pglCompileShader) n_ok++; else printf("VERIFYPTR FAIL pglCompileShader=NULL\n");
    if (pglGetShaderiv) n_ok++; else printf("VERIFYPTR FAIL pglGetShaderiv=NULL\n");
    if (pglGetShaderInfoLog) n_ok++; else printf("VERIFYPTR FAIL pglGetShaderInfoLog=NULL\n");
    if (pglDeleteShader) n_ok++; else printf("VERIFYPTR FAIL pglDeleteShader=NULL\n");
    if (pglCreateProgram) n_ok++; else printf("VERIFYPTR FAIL pglCreateProgram=NULL\n");
    if (pglAttachShader) n_ok++; else printf("VERIFYPTR FAIL pglAttachShader=NULL\n");
    if (pglLinkProgram) n_ok++; else printf("VERIFYPTR FAIL pglLinkProgram=NULL\n");
    if (pglGetProgramiv) n_ok++; else printf("VERIFYPTR FAIL pglGetProgramiv=NULL\n");
    if (pglGetProgramInfoLog) n_ok++; else printf("VERIFYPTR FAIL pglGetProgramInfoLog=NULL\n");
    if (pglUseProgram) n_ok++; else printf("VERIFYPTR FAIL pglUseProgram=NULL\n");
    if (pglDeleteProgram) n_ok++; else printf("VERIFYPTR FAIL pglDeleteProgram=NULL\n");
    if (pglGetUniformLocation) n_ok++; else printf("VERIFYPTR FAIL pglGetUniformLocation=NULL\n");
    if (pglUniform1i) n_ok++; else printf("VERIFYPTR FAIL pglUniform1i=NULL\n");
    if (pglActiveTexture) n_ok++; else printf("VERIFYPTR FAIL pglActiveTexture=NULL\n");
      printf("VERIFYPTRS nonnull=%d/44\n", n_ok); fflush(stdout);
      if (n_ok != 44) { fprintf(stderr, "ERROR VERIFYPTRS %d/44\n", n_ok); return 6; } }

    rstep("before isolated GetString sequence");
    const unsigned char *raw_vendor = dump_gl_string_isolated("GL_VENDOR", GL_VENDOR, context, display, pglGetString);
    const unsigned char *raw_renderer = dump_gl_string_isolated("GL_RENDERER", GL_RENDERER, context, display, pglGetString);
    const unsigned char *raw_version = dump_gl_string_isolated("GL_VERSION", GL_VERSION, context, display, pglGetString);
    const unsigned char *raw_shading = dump_gl_string_isolated("GL_SHADING_LANGUAGE_VERSION", GL_SHADING_LANGUAGE_VERSION, context, display, pglGetString);
    rstep("after isolated GetString sequence");
    printf("GLSTRINGS vendor=%s renderer=%s version=%s shading=%s\n",
           raw_vendor ? (const char *)raw_vendor : "(null)",
           raw_renderer ? (const char *)raw_renderer : "(null)",
           raw_version ? (const char *)raw_version : "(null)",
           raw_shading ? (const char *)raw_shading : "(null)");
    fflush(stdout);
    if (pglGetError) {
        GLenum gerr_after_strings = pglGetError();
        printf("GL_GETERROR_AFTER_STRINGS=0x%x\n", gerr_after_strings);
        fflush(stdout);
    }
    /* Z5-PROBE-FIX: aucun rappel glGetString; reutilisation des pointeurs
     * bruts deja journalises et contenus verifies ci-dessus. */
    const char *renderer = raw_renderer ? (const char *)raw_renderer : "(null)";
    const char *vendor = raw_vendor ? (const char *)raw_vendor : "(null)";
    int result = 0;
    int fb;
    rstep("check fallback: renderer contains llvmpipe");
    fb = contains_ci(renderer, "llvmpipe");
    printf("CHECK renderer~llvmpipe=%d\n", fb); fflush(stdout);
    rstep("check fallback: renderer contains softpipe");
    fb |= contains_ci(renderer, "softpipe");
    printf("CHECK renderer~softpipe=%d (cumulatif)\n", fb); fflush(stdout);
    rstep("check fallback: renderer contains swrast");
    fb |= contains_ci(renderer, "swrast");
    printf("CHECK renderer~swrast=%d (cumulatif)\n", fb); fflush(stdout);
    rstep("check fallback: vendor contains llvmpipe");
    fb |= contains_ci(vendor, "llvmpipe");
    printf("CHECK vendor~llvmpipe=%d (cumulatif)\n", fb); fflush(stdout);
    rstep("check fallback: vendor contains software");
    fb |= contains_ci(vendor, "software");
    printf("CHECK vendor~software=%d (cumulatif)\n", fb); fflush(stdout);
    if (fb) {
        fprintf(stderr, "ERROR software fallback detected\n");
        result = 3;
    } else {
        int has_zink, has_rad;
        rstep("check RADV: renderer contains zink");
        has_zink = contains_ci(renderer, "zink");
        printf("CHECK renderer~zink=%d\n", has_zink); fflush(stdout);
        rstep("check RADV: renderer contains radv");
        has_rad = contains_ci(renderer, "radv");
        printf("CHECK renderer~radv=%d\n", has_rad); fflush(stdout);
        rstep("check RADV: renderer contains magellan");
        has_rad |= contains_ci(renderer, "magellan");
        printf("CHECK renderer~magellan_cumulatif=%d\n", has_rad); fflush(stdout);
        if (!has_zink || !has_rad) {
            fprintf(stderr, "ERROR RADV/Zink not verified in GL_RENDERER=%s\n", renderer);
            result = 4;
        } else {
            printf("RADV_PATH=verified (zink+radv/magellan in GL_RENDERER)\n");
            fflush(stdout);
        }
    }

    GLuint program = 0, vs = 0, fs = 0, src_tex = 0, fbo_tex = 0, fbo = 0, vbo = 0, vao = 0;
    if (result == 0) {
        static const char *vs_src =
            "#version 330 core\n"
            "layout(location = 0) in vec2 pos;\n"
            "out vec2 uv;\n"
            "void main() { uv = 0.5 * pos + 0.5; gl_Position = vec4(pos, 0.0, 1.0); }\n";
        static const char *fs_src =
            "#version 330 core\n"
            "in vec2 uv;\n"
            "uniform sampler2D tex;\n"
            "out vec4 fragColor;\n"
            "void main() { fragColor = texture(tex, uv); }\n";
        /* Z5-SHADER-DIAG: minimal d'abord, puis originaux, chaine conditionnelle. */
        static const char *minimal_vs_src =
            "#version 330 core\n"
            "void main() { gl_Position = vec4(0.0); }\n";
        GLuint vs_min = compile_shader_diag(GL_VERTEX_SHADER, minimal_vs_src, "MINIMAL_VS", context);
        if (!vs_min) {
            fprintf(stderr, "ERROR minimal vertex shader failed to compile\n");
            result = 7;
        } else {
            rstep("SHADERDIAG minimal VS ok, deleting it before original VS");
            pglDeleteShader(vs_min);
            rstep("SHADERDIAG minimal VS deleted");
            vs = compile_shader_diag(GL_VERTEX_SHADER, vs_src, "ORIG_VS", context);
            if (!vs) {
                fprintf(stderr, "ERROR original vertex shader failed to compile\n");
                result = 8;
            } else {
                fs = compile_shader_diag(GL_FRAGMENT_SHADER, fs_src, "ORIG_FS", context);
                if (!fs) {
                    fprintf(stderr, "ERROR original fragment shader failed to compile\n");
                    result = 9;
                }
            }
        }
        if (vs && fs) {
            program = pglCreateProgram();
            pglAttachShader(program, vs); pglAttachShader(program, fs);
            rstep("before link program");
            pglLinkProgram(program);
            rstep("after link program");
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

    if (result == 0) {
        static uint8_t tex[TEX_W * TEX_H * 4];
        for (uint32_t y = 0; y < TEX_H; y++)
            for (uint32_t x = 0; x < TEX_W; x++)
                pattern_px(x, y, &tex[(y * TEX_W + x) * 4]);
        FILE *tf = fopen(argv[1], "wb");
        if (!tf) { fprintf(stderr, "ERROR cannot open %s\n", argv[1]); result = 6; }
        else { fwrite(tex, 1, sizeof(tex), tf); fclose(tf); }

        rstep("before texture upload");
        pglGenTextures(1, &src_tex);
        pglBindTexture(GL_TEXTURE_2D, src_tex);
        pglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        pglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TEX_W, TEX_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        rstep("after texture upload");
        if (pglGetError() != GL_NO_ERROR) { fprintf(stderr, "ERROR GL error after texture upload\n"); result = 6; }

        pglGenTextures(1, &fbo_tex);
        pglBindTexture(GL_TEXTURE_2D, fbo_tex);
        pglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pglGenFramebuffers(1, &fbo);
        pglBindFramebuffer(GL_FRAMEBUFFER, fbo);
        pglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex, 0);
        rstep("before FBO completeness check");
        if (pglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "ERROR fbo incomplete\n");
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
        pglViewport(0, 0, W, H);
        pglActiveTexture(GL_TEXTURE0);
        pglBindTexture(GL_TEXTURE_2D, src_tex);
        pglUniform1i(pglGetUniformLocation(program, "tex"), 0);
        pglClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        pglClear(GL_COLOR_BUFFER_BIT);
        rstep("before draw");
        pglDrawArrays(GL_TRIANGLES, 0, 3);
        rstep("after draw call");
        pglFinish();
        rstep("after finish");
        GLenum err = pglGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "ERROR glGetError=0x%x after draw\n", err);
            result = 6;
        } else {
            static uint8_t pixels[W * H * 4];
            pglPixelStorei(GL_PACK_ALIGNMENT, 1);
            rstep("before readPixels");
            pglReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            rstep("after readPixels");
            err = pglGetError();
            if (err != GL_NO_ERROR) {
                fprintf(stderr, "ERROR glGetError=0x%x after readPixels\n", err);
                result = 6;
            } else {
                FILE *out = fopen(argv[2], "wb");
                if (!out) { fprintf(stderr, "ERROR cannot open %s\n", argv[2]); result = 6; }
                else { fwrite(pixels, 1, sizeof(pixels), out); fclose(out); }
                printf("READBACK written %dx%d\n", W, H);
            }
        }
        pglBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    if (fbo) pglDeleteFramebuffers(1, &fbo);
    if (fbo_tex && pglDeleteTextures) pglDeleteTextures(1, &fbo_tex);
    if (src_tex && pglDeleteTextures) pglDeleteTextures(1, &src_tex);
    if (vbo) pglDeleteBuffers(1, &vbo);
    if (vao) pglDeleteVertexArrays(1, &vao);
    if (program) pglDeleteProgram(program);
    if (vs) pglDeleteShader(vs);
    if (fs) pglDeleteShader(fs);

    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface);
    eglDestroyContext(display, context);
    eglTerminate(display);
    printf("RUN success=%d\n", result == 0);
    return result;
}
