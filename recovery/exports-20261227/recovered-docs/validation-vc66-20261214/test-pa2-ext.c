
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <setjmp.h>
#include <signal.h>
typedef int jint;
typedef long jlong;
typedef void *jclass;
#define JNIEXPORT
#define JNICALL
#define ANDROID_LOG_WARN 5
#define TAG "test"
#define __android_log_print(...) do { } while (0)
static inline int min_i(int a, int b) { return a < b ? a : b; }
static inline int max_i(int a, int b) { return a > b ? a : b; }
static sigjmp_buf *bus_jmp;
typedef struct { int left, top, right, bottom; } ARect;
typedef struct { void *bits; int stride; } MockBuf;
typedef struct { MockBuf buf; ARect dirty; int locked; int translucent; } Window;
JNIEXPORT jint JNICALL windowBlitShm_test(void *env, void *cls, jlong ptr, jlong shmPtr, jint offset, jint stride, jint format, jint srcW, jint srcH, jint dx, jint dy, jint dw, jint dh) {
    Window *win = (Window *) (intptr_t) ptr;
    if (!win->locked || dw <= 0 || dh <= 0 || srcW <= 0 || srcH <= 0 || stride < srcW * 4 || offset < 0) return 0;
    int x0 = max_i(dx, win->dirty.left), y0 = max_i(dy, win->dirty.top);
    int x1 = min_i(dx + dw, win->dirty.right), y1 = min_i(dy + dh, win->dirty.bottom);
    if (x0 >= x1 || y0 >= y1) return 0;
    const uint8_t *base = (const uint8_t *) (intptr_t) shmPtr + offset;
    uint32_t alphaMask = format == 1 ? 0xff000000u : 0;
    int scaled = dw != srcW || dh != srcH;
    uint32_t sx = ((uint32_t) srcW << 16) / (uint32_t) dw;
    uint32_t sy = ((uint32_t) srcH << 16) / (uint32_t) dh;
    uint32_t *px = win->buf.bits;
    int fullWidth = x0 == dx && x1 == dx + dw;
    int up2 = format == 1 && fullWidth && dw == 2 * srcW && dh == 2 * srcH;
    int upscale = format == 1 && fullWidth && !up2 && dw >= srcW && dh >= srcH && scaled && srcW < 65536 && srcH < 65536;
    int downK = 0;
    if (format == 1 && scaled && srcW > dw && srcH > dh && srcW % dw == 0 && srcH % dh == 0 && srcW / dw == srcH / dh) {
        downK = srcW / dw;
    }
    uint32_t *tmpRow = NULL;
    if ((up2 || upscale) && (tmpRow = malloc((size_t) dw * 4)) == NULL) {
        up2 = 0;
        upscale = 0;
    }
    sigjmp_buf jmp;
    int result = 0;
    if (sigsetjmp(jmp, 1) == 0) {
        bus_jmp = &jmp;
        if (up2) {
            for (int srcRow = 0; srcRow < srcH; srcRow++) {
                int ry0 = dy + 2 * srcRow, ry1 = ry0 + 2;
                if (ry1 <= y0 || ry0 >= y1) continue;
                const uint32_t *src = (const uint32_t *) (base + (size_t) srcRow * stride);
                for (int x = 0; x < srcW; x++) {
                    uint32_t p = src[x] | alphaMask;
                    uint32_t v = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
                    tmpRow[2 * x] = v;
                    tmpRow[2 * x + 1] = v;
                }
                for (int y = max_i(ry0, y0); y < min_i(ry1, y1); y++) {
                    memcpy(px + (size_t) y * win->buf.stride + dx, tmpRow, (size_t) dw * 4);
                }
            }
        } else if (upscale) {
            uint32_t accY = 0, thrY = 0;
            int relY = 0;
            for (int srcRow = 0; srcRow < srcH && relY < dh; srcRow++) {
                thrY += 65536u;
                int relY0 = relY;
                while (relY < dh && accY < thrY) {
                    relY++;
                    accY += sy;
                }
                int visY0 = max_i(dy + relY0, y0), visY1 = min_i(dy + relY, y1);
                if (visY0 >= visY1) continue;
                const uint32_t *src = (const uint32_t *) (base + (size_t) srcRow * stride);
                uint32_t accX = 0, thrX = 0;
                int x = 0;
                for (int srcX = 0; srcX < srcW && x < dw; srcX++) {
                    thrX += 65536u;
                    uint32_t p = src[srcX] | alphaMask;
                    uint32_t v = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
                    while (x < dw && accX < thrX) {
                        tmpRow[x++] = v;
                        accX += sx;
                    }
                }
                for (int y = visY0; y < visY1; y++) {
                    memcpy(px + (size_t) y * win->buf.stride + dx, tmpRow, (size_t) dw * 4);
                }
            }
        } else if (downK >= 2) {
            for (int y = y0; y < y1; y++) {
                const uint32_t *src = (const uint32_t *) (base + (size_t) (y - dy) * downK * stride);
                uint32_t *dst = px + (size_t) y * win->buf.stride;
                int srcX = (x0 - dx) * downK;
                for (int x = x0; x < x1; x++) {
                    uint32_t p = src[srcX] | alphaMask;
                    srcX += downK;
                    dst[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
                }
            }
        } else {
            for (int y = y0; y < y1; y++) {
                int srcY = scaled ? (int) (((uint32_t) (y - dy) * sy) >> 16) : y - dy;
                const uint32_t *src = (const uint32_t *) (base + (size_t) srcY * stride);
                uint32_t *dst = px + (size_t) y * win->buf.stride;
                for (int x = x0; x < x1; x++) {
                    uint32_t p = src[scaled ? (int) (((uint32_t) (x - dx) * sx) >> 16) : x - dx] | alphaMask;
                    uint32_t v = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
                    uint32_t a = v >> 24;
                    if (format == 1 || a == 255) {
                        dst[x] = v;
                    } else if (a != 0 && win->translucent) {
                        uint32_t d = dst[x], k = 255 - a;
                        uint32_t rb = ((d & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                        uint32_t ag = (((d >> 8) & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                        dst[x] = v + rb + (ag << 8);
                    } else if (a != 0) {
                        uint32_t d = dst[x], k = 255 - a;
                        uint32_t rb = ((d & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                        uint32_t g = ((d & 0x0000ff00u) * k + 0x00008000u) >> 8 & 0x0000ff00u;
                        dst[x] = 0xff000000u | ((v & 0x00ffffffu) + rb + g);
                    }
                }
            }
        }
    } else {
        __android_log_print(ANDROID_LOG_WARN, TAG, "SIGBUS reading client buffer");
        result = -1;
    }
    bus_jmp = NULL;
    free(tmpRow);
    return result;
}

static void ref_blit(const uint8_t *base, int stride, int format, int srcW, int srcH,
                     uint32_t *px, int dstride, int dx, int dy, int dw, int dh,
                     int x0, int y0, int x1, int y1, int translucent) {
    uint32_t alphaMask = format == 1 ? 0xff000000u : 0;
    int scaled = dw != srcW || dh != srcH;
    uint32_t sx = ((uint32_t) srcW << 16) / (uint32_t) dw;
    uint32_t sy = ((uint32_t) srcH << 16) / (uint32_t) dh;
    for (int y = y0; y < y1; y++) {
        int srcY = scaled ? (int) (((uint32_t) (y - dy) * sy) >> 16) : y - dy;
        const uint32_t *src = (const uint32_t *) (base + (size_t) srcY * stride);
        uint32_t *dst = px + (size_t) y * dstride;
        for (int x = x0; x < x1; x++) {
            uint32_t p = src[scaled ? (int) (((uint32_t) (x - dx) * sx) >> 16) : x - dx] | alphaMask;
            uint32_t v = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
            uint32_t a = v >> 24;
            if (format == 1 || a == 255) {
                dst[x] = v;
            } else if (a != 0 && translucent) {
                uint32_t d = dst[x], k = 255 - a;
                uint32_t rb = ((d & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                uint32_t ag = (((d >> 8) & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                dst[x] = v + rb + (ag << 8);
            } else if (a != 0) {
                uint32_t d = dst[x], k = 255 - a;
                uint32_t rb = ((d & 0x00ff00ffu) * k + 0x00800080u) >> 8 & 0x00ff00ffu;
                uint32_t g = ((d & 0x0000ff00u) * k + 0x00008000u) >> 8 & 0x0000ff00u;
                dst[x] = 0xff000000u | ((v & 0x00ffffffu) + rb + g);
            }
        }
    }
}

static uint32_t rng_state = 12345;
static uint32_t rnd(void) { rng_state = rng_state * 1664525u + 1013904223u; return rng_state >> 8; }

int main(void) {
    int fails = 0, total = 0;
    struct { int sw, sh, dw, dh; } geoms[] = {
        {1,1,1,1},{2,3,2,3},{3,2,6,4},{5,4,10,8},{5,4,15,12},{480,600,480,600},
        {885,672,885,672},{885,672,1770,1344},{885,672,2655,2016},{885,672,1327,1008},
        {2655,2016,885,672},{1770,1344,885,672},{270,200,885,672},{885,672,270,200},
        {100,80,150,120},{100,80,33,27},{7,5,21,15},{7,5,3,2},{640,480,320,240},
        {640,480,1280,480},{640,480,640,960},{4,4,4,12},{4,4,12,4},{9,9,9,9},
    };
    int offs[][2] = {{0,0},{3,5},{-2,4},{7,-3},{0,9}};
    for (size_t gi = 0; gi < sizeof(geoms)/sizeof(geoms[0]); gi++) {
      for (size_t oi = 0; oi < sizeof(offs)/sizeof(offs[0]); oi++) {
       for (int clip = 0; clip < 5; clip++) {
        for (int padCase = 0; padCase < 2; padCase++) {
         for (int format = 0; format < 2; format++) {
            int sw=geoms[gi].sw, sh=geoms[gi].sh, dw=geoms[gi].dw, dh=geoms[gi].dh;
            int dx=offs[oi][0], dy=offs[oi][1];
            int sstride = sw + (padCase ? 3 : 0);
            int dstride = dw + (padCase ? 5 : 0);
            int W = dx + dw + 16, H = dy + dh + 16;
            if (W < dw+8 || H < dh+8) continue;
            /* window buffer must contain dst rect; use big canvas offset by -min(dx,0) semantics: dirty coords are window coords; layer at dx,dy may be negative -> clip handles. Canvas origin = window origin; require dx>=-svg via shifting canvas: we place window origin at (16,16) of canvas and adjust. */
            int OX = 16, OY = 16;
            int CW = W + 32, CH = H + 32;
            uint32_t *srcbuf = malloc((size_t)sstride*sh*4);
            uint32_t *canvA = malloc((size_t)CW*CH*4);
            uint32_t *canvB = malloc((size_t)CW*CH*4);
            for (int i=0;i<sstride*sh;i++) srcbuf[i]=rnd();
            for (int i=0;i<CW*CH;i++) canvA[i]=canvB[i]=0xdead0000u | (rnd() & 0xffff);
            int dl=OX+dx, dt=OY+dy, dr=dl+dw, db=dt+dh;
            int x0=dl,y0=dt,x1=dr,y1=db;
            if (clip==1) { y0+=1; }
            if (clip==2) { x0+=2; }
            if (clip==3) { y1-=2; x1-=1; }
            if (clip==4) { y0=dt+dh/2; x0=dl+dw/3; }
            /* dirty expressed in window coords for the function under test, and absolute canvas coords for ref */
            Window win; memset(&win,0,sizeof win);
            win.locked=1; win.translucent=1;
            win.dirty=(ARect){x0-OX,y0-OY,x1-OX,y1-OY};
            win.buf.bits=canvA; win.buf.stride=CW;
            /* function px indexing uses win->buf.stride and absolute y rows starting at dirty coords -> we instead position bits at canvas origin offset: trick: bits = canvA - OX - OY*CW not possible for negative. Instead set bits=canvA and dirty/dx/dy all in canvas coords for BOTH impls: pass dx+OX etc to fn, dirty absolute. Equivalent geometry. */
            win.dirty=(ARect){x0,y0,x1,y1};
            int dw_ = dw, dh_ = dh;
            int r = windowBlitShm_test(NULL,NULL,(jlong)(intptr_t)&win,(jlong)(intptr_t)srcbuf,0,sstride*4,format,sw,sh,dx+OX,dy+OY,dw_,dh_);
            ref_blit((const uint8_t*)srcbuf,sstride*4,format,sw,sh,canvB,CW,dx+OX,dy+OY,dw_,dh_,x0,y0,x1,y1,1);
            total++;
            if (r!=0 || memcmp(canvA,canvB,(size_t)CW*CH*4)!=0) {
                fails++;
                if (fails<=3) {
                    printf("FAIL geom=%dx%d->%dx%d off=%d,%d clip=%d pad=%d fmt=%d r=%d\n",sw,sh,dw,dh,dx,dy,clip,padCase,format,r);
                    for (int i=0;i<CW*CH;i++) if (canvA[i]!=canvB[i]) { printf(" first diff idx=%d got=%08x want=%08x\n",i,canvA[i],canvB[i]); break; }
                }
            }
            free(srcbuf); free(canvA); free(canvB);
         }
        }
       }
      }
    }
    printf("PA2-EXTRACTED total=%d fails=%d\n", total, fails);
    return fails!=0;
}
