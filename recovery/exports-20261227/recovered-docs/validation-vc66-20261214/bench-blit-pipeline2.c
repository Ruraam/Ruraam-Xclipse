#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#if defined(__ARM_NEON__) || defined(__aarch64__)
#include <arm_neon.h>
#define HAVE_NEON 1
#endif

static inline uint32_t swz(uint32_t p) {
    return (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
}

static void ref_generic(const uint32_t *src, int sw, int sh, int sstride_px, int format,
                        uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t alpha_mask = format == 1 ? 0xff000000u : 0;
    int scaled = dw != sw || dh != sh;
    uint32_t sx = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t sy = ((uint32_t) sh << 16) / (uint32_t) dh;
    for (int y = 0; y < dh; y++) {
        int srcY = scaled ? (int) (((uint32_t) y * sy) >> 16) : y;
        const uint32_t *srow = src + (size_t) srcY * sstride_px;
        uint32_t *drow = dst + (size_t) y * dstride_px;
        for (int x = 0; x < dw; x++) {
            int srcX = scaled ? (int) (((uint32_t) x * sx) >> 16) : x;
            drow[x] = swz(srow[srcX] | alpha_mask);
        }
    }
}

static void hist_storecopy(const uint32_t *src, int sw, int sh, int sstride_px, int format, uint32_t *store) {
    uint32_t alpha = format == 1 ? 0xff000000u : 0;
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d = store + (size_t) y * sw;
        uint32_t all = 0xff000000u;
        for (int x = 0; x < sw; x++) {
            uint32_t p = s[x] | alpha;
            all &= p;
            d[x] = swz(p);
        }
        (void) all;
    }
}

static void hist_blit(const uint32_t *store, int sw, int sh, uint32_t *dst, int dw, int dh, int dstride_px) {
    int scaled = dw != sw || dh != sh;
    uint32_t sx = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t sy = ((uint32_t) sh << 16) / (uint32_t) dh;
    for (int y = 0; y < dh; y++) {
        int srcY = scaled ? (int) (((uint32_t) y * sy) >> 16) : y;
        const uint32_t *srow = store + (size_t) srcY * sw;
        uint32_t *drow = dst + (size_t) y * dstride_px;
        if (!scaled) {
            memcpy(drow, srow, (size_t) dw * 4);
        } else {
            for (int x = 0; x < dw; x++) drow[x] = srow[(int) (((uint32_t) x * sx) >> 16)];
        }
    }
}

static void fast_generic(const uint32_t *src, int sw, int sh, int sstride_px, int format,
                         uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t alpha_mask = format == 1 ? 0xff000000u : 0;
    int scaled = dw != sw || dh != sh;
    uint32_t sx = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t sy = ((uint32_t) sh << 16) / (uint32_t) dh;
    for (int y = 0; y < dh; y++) {
        int srcY = scaled ? (int) (((uint32_t) y * sy) >> 16) : y;
        const uint32_t *srow = src + (size_t) srcY * sstride_px;
        uint32_t *drow = dst + (size_t) y * dstride_px;
        for (int x = 0; x < dw; x++) {
            int srcX = scaled ? (int) (((uint32_t) x * sx) >> 16) : x;
            drow[x] = swz(srow[srcX] | alpha_mask);
        }
    }
}

static void fast_unscaled_xrgb(const uint32_t *src, int sw, int sh, int sstride_px,
                               uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d = dst + (size_t) y * dstride_px;
        for (int x = 0; x < sw; x++) d[x] = swz(s[x] | 0xff000000u);
    }
}

#ifdef HAVE_NEON
static void fast_unscaled_xrgb_neon(const uint32_t *src, int sw, int sh, int sstride_px,
                                    uint32_t *dst, int dstride_px) {
    static const uint8_t idx[16] = {2,1,0,3, 6,5,4,7, 10,9,8,11, 14,13,12,15};
    uint8x16_t shuffle = vld1q_u8(idx);
    uint32x4_t alpha = vdupq_n_u32(0xff000000u);
    for (int y = 0; y < sh; y++) {
        const uint8_t *s = (const uint8_t *) (src + (size_t) y * sstride_px);
        uint8_t *d = (uint8_t *) (dst + (size_t) y * dstride_px);
        int x = 0;
        for (; x + 4 <= sw; x += 4) {
            uint32x4_t v = vorrq_u32(vld1q_u32((const uint32_t *) (s + x * 4)), alpha);
            uint8x16_t bytes = vqtbl1q_u8((uint8x16_t) v, shuffle);
            vst1q_u8(d + x * 4, bytes);
        }
        for (; x < sw; x++) {
            uint32_t p = ((const uint32_t *) s)[x] | 0xff000000u;
            ((uint32_t *) d)[x] = swz(p);
        }
    }
}
#endif

static inline int ceil_fix(int j, uint32_t fix) {
    return (int) (((int64_t) j * 65536 + (int64_t) fix - 1) / (int64_t) fix);
}

/* upscale by fixed-point boundary replication, built into first dst row of each group */
static void up_fixed_direct(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t fixX = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t fixY = ((uint32_t) sh << 16) / (uint32_t) dh;
    for (int sy = 0; sy < sh; sy++) {
        int y0 = ceil_fix(sy, fixY);
        int y1 = ceil_fix(sy + 1, fixY);
        if (y1 > dh) y1 = dh;
        if (y0 >= y1) continue;
        const uint32_t *s = src + (size_t) sy * sstride_px;
        uint32_t *d0 = dst + (size_t) y0 * dstride_px;
        for (int sx = 0; sx < sw; sx++) {
            int x0 = ceil_fix(sx, fixX);
            int x1 = ceil_fix(sx + 1, fixX);
            if (x1 > dw) x1 = dw;
            uint32_t v = swz(s[sx] | 0xff000000u);
            for (int x = x0; x < x1; x++) d0[x] = v;
        }
        for (int y = y0 + 1; y < y1; y++) memcpy(dst + (size_t) y * dstride_px, d0, (size_t) dw * 4);
    }
}

/* same mapping via a temp row, then memcpy into every visible dst row */
static void up_fixed_temp(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t fixX = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t fixY = ((uint32_t) sh << 16) / (uint32_t) dh;
    uint32_t *tmp = malloc((size_t) dw * 4);
    if (!tmp) return;
    for (int sy = 0; sy < sh; sy++) {
        int y0 = ceil_fix(sy, fixY);
        int y1 = ceil_fix(sy + 1, fixY);
        if (y1 > dh) y1 = dh;
        if (y0 >= y1) continue;
        const uint32_t *s = src + (size_t) sy * sstride_px;
        for (int sx = 0; sx < sw; sx++) {
            int x0 = ceil_fix(sx, fixX);
            int x1 = ceil_fix(sx + 1, fixX);
            if (x1 > dw) x1 = dw;
            uint32_t v = swz(s[sx] | 0xff000000u);
            for (int x = x0; x < x1; x++) tmp[x] = v;
        }
        for (int y = y0; y < y1; y++) memcpy(dst + (size_t) y * dstride_px, tmp, (size_t) dw * 4);
    }
    free(tmp);
}

/* integer downscale k = sw/dw == sh/dh by stepping */
static void down_step(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    int k = sw / dw;
    if (k < 1) k = 1;
    for (int y = 0; y < dh; y++) {
        const uint32_t *s = src + (size_t) (y * k) * sstride_px;
        uint32_t *d = dst + (size_t) y * dstride_px;
        for (int x = 0; x < dw; x++) d[x] = swz(s[x * k] | 0xff000000u);
    }
    (void) sh;
}

/* x2 exact replication, direct into first row + memcpy repeat */
static void up2_repl_direct(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (2 * y) * dstride_px;
        for (int x = 0; x < sw; x++) {
            uint32_t v = swz(s[x] | 0xff000000u);
            d0[2 * x] = v;
            d0[2 * x + 1] = v;
        }
        memcpy(d0 + dstride_px, d0, (size_t) sw * 2 * 4);
    }
}

/* x2: swizzle row to temp, replicate temp to dst row, memcpy repeat */
static void up2_repl_temp(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dstride_px) {
    uint32_t *tmp = malloc((size_t) dw * 4);
    if (!tmp) return;
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (2 * y) * dstride_px;
        for (int x = 0; x < sw; x++) tmp[x] = swz(s[x] | 0xff000000u);
        for (int x = 0; x < sw; x++) {
            d0[2 * x] = tmp[x];
            d0[2 * x + 1] = tmp[x];
        }
        memcpy(d0 + dstride_px, d0, (size_t) dw * 4);
    }
    free(tmp);
}

static inline void store_rep(uint32_t *d, int x0, int x1, uint32_t v) {
    switch (x1 - x0) {
        case 1: d[x0] = v; break;
        case 2: d[x0] = v; d[x0 + 1] = v; break;
        case 3: d[x0] = v; d[x0 + 1] = v; d[x0 + 2] = v; break;
        case 4: d[x0] = v; d[x0 + 1] = v; d[x0 + 2] = v; d[x0 + 3] = v; break;
        default: for (int x = x0; x < x1; x++) d[x] = v; break;
    }
}

/* fixed-point boundaries with switch stores, direct into first row */
static void up_fixed_switch_direct(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t fixX = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t fixY = ((uint32_t) sh << 16) / (uint32_t) dh;
    for (int sy = 0; sy < sh; sy++) {
        int y0 = ceil_fix(sy, fixY);
        int y1 = ceil_fix(sy + 1, fixY);
        if (y1 > dh) y1 = dh;
        if (y0 >= y1) continue;
        const uint32_t *s = src + (size_t) sy * sstride_px;
        uint32_t *d0 = dst + (size_t) y0 * dstride_px;
        for (int sx = 0; sx < sw; sx++) {
            int x0 = ceil_fix(sx, fixX);
            int x1 = ceil_fix(sx + 1, fixX);
            if (x1 > dw) x1 = dw;
            store_rep(d0, x0, x1, swz(s[sx] | 0xff000000u));
        }
        for (int y = y0 + 1; y < y1; y++) memcpy(dst + (size_t) y * dstride_px, d0, (size_t) dw * 4);
    }
}

/* fixed-point boundaries with switch stores via temp row */
static void up_fixed_switch_temp(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t fixX = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t fixY = ((uint32_t) sh << 16) / (uint32_t) dh;
    uint32_t *tmp = malloc((size_t) dw * 4);
    if (!tmp) return;
    for (int sy = 0; sy < sh; sy++) {
        int y0 = ceil_fix(sy, fixY);
        int y1 = ceil_fix(sy + 1, fixY);
        if (y1 > dh) y1 = dh;
        if (y0 >= y1) continue;
        const uint32_t *s = src + (size_t) sy * sstride_px;
        for (int sx = 0; sx < sw; sx++) {
            int x0 = ceil_fix(sx, fixX);
            int x1 = ceil_fix(sx + 1, fixX);
            if (x1 > dw) x1 = dw;
            store_rep(tmp, x0, x1, swz(s[sx] | 0xff000000u));
        }
        for (int y = y0; y < y1; y++) memcpy(dst + (size_t) y * dstride_px, tmp, (size_t) dw * 4);
    }
    free(tmp);
}

/* Bresenham upscale: incremental accumulator, exactly the fixed-point mapping, no division */
static void up_bres_direct(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dw, int dh, int dstride_px) {
    uint32_t fixX = ((uint32_t) sw << 16) / (uint32_t) dw;
    uint32_t fixY = ((uint32_t) sh << 16) / (uint32_t) dh;
    uint32_t accY = 0;
    uint32_t thrY = 0;
    int y = 0;
    for (int sy = 0; sy < sh && y < dh; sy++) {
        thrY += 65536u;
        int y0 = y;
        while (y < dh && accY < thrY) { y++; accY += fixY; }
        if (y0 >= y) continue;
        const uint32_t *s = src + (size_t) sy * sstride_px;
        uint32_t *d0 = dst + (size_t) y0 * dstride_px;
        uint32_t accX = 0;
        uint32_t thrX = 0;
        int x = 0;
        for (int sx = 0; sx < sw && x < dw; sx++) {
            thrX += 65536u;
            uint32_t v = swz(s[sx] | 0xff000000u);
            while (x < dw && accX < thrX) { d0[x++] = v; accX += fixX; }
        }
        for (int yy = y0 + 1; yy < y; yy++) memcpy(dst + (size_t) yy * dstride_px, d0, (size_t) dw * 4);
    }
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static int cmp_long(const void *a, const void *b) {
    long x = *(const long *) a, y = *(const long *) b;
    return (x > y) - (x < y);
}

typedef void (*bench_fn)(void *ctx);
struct ctx { const uint32_t *src; uint32_t *store; uint32_t *dst; int sw, sh, sstride, format, dw, dh, dstride; };
struct cand { const char *label; bench_fn fn; };

static void call_hist(void *c) { struct ctx *x = c; hist_storecopy(x->src, x->sw, x->sh, x->sstride, x->format, x->store); hist_blit(x->store, x->sw, x->sh, x->dst, x->dw, x->dh, x->dstride); }
static void call_generic(void *c) { struct ctx *x = c; fast_generic(x->src, x->sw, x->sh, x->sstride, x->format, x->dst, x->dw, x->dh, x->dstride); }
static void call_unscaled(void *c) { struct ctx *x = c; fast_unscaled_xrgb(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_up_direct(void *c) { struct ctx *x = c; up_fixed_direct(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
static void call_up_temp(void *c) { struct ctx *x = c; up_fixed_temp(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
static void call_down(void *c) { struct ctx *x = c; down_step(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
static void call_up2_direct(void *c) { struct ctx *x = c; up2_repl_direct(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_up2_temp(void *c) { struct ctx *x = c; up2_repl_temp(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dstride); }
static void call_up_switch_direct(void *c) { struct ctx *x = c; up_fixed_switch_direct(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
static void call_up_switch_temp(void *c) { struct ctx *x = c; up_fixed_switch_temp(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
static void call_up_bres(void *c) { struct ctx *x = c; up_bres_direct(x->src, x->sw, x->sh, x->sstride, x->dst, x->dw, x->dh, x->dstride); }
#ifdef HAVE_NEON
static void call_neon(void *c) { struct ctx *x = c; fast_unscaled_xrgb_neon(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
#endif

static void bench_multi(struct cand *cands, int n, struct ctx *x, const uint32_t *ref, int iters) {
    long **times = malloc(sizeof(long *) * n);
    int *ok = malloc(sizeof(int) * n);
    for (int c = 0; c < n; c++) {
        times[c] = malloc(sizeof(long) * iters);
        for (int i = 0; i < 5; i++) cands[c].fn(x);
    }
    volatile double burn = 0;
    for (int iter = 0; iter < iters; iter++) {
        int start = iter % n;
        for (int j = 0; j < n; j++) {
            int c = (start + j) % n;
            double t0 = now_ms();
            cands[c].fn(x);
            times[c][iter] = (long) ((now_ms() - t0) * 1000);
        }
    }
    (void) burn;
    size_t bytes = (size_t) x->dw * x->dh * 4;
    for (int c = 0; c < n; c++) {
        cands[c].fn(x);
        ok[c] = memcmp(x->dst, ref, bytes) == 0;
        qsort(times[c], iters, sizeof(long), cmp_long);
        long med = times[c][iters / 2];
        long p95 = times[c][(int) (iters * 0.95)];
        long p99 = times[c][(int) (iters * 0.99)];
        double mpix = (double) x->dw * x->dh / 1e6;
        printf("%-28s med=%7.3fms p95=%7.3fms p99=%7.3fms  %7.1f Mpx/s(dst)  %s\n",
               cands[c].label, med / 1000.0, p95 / 1000.0, p99 / 1000.0,
               mpix / (med / 1000000.0), ok[c] ? "PIXELS-OK" : "MISMATCH");
        free(times[c]);
    }
    free(times); free(ok);
}

int main(void) {
    struct { int sw, sh, dw, dh, pad; const char *name; } cases[] = {
        {480, 600, 480, 600, 0, "480x600 x1 packed"},
        {480, 600, 480, 600, 16, "480x600 x1 stride+64B"},
        {885, 672, 885, 672, 0, "885x672 x1 packed"},
        {1440, 3120, 1440, 3120, 0, "1440x3120 x1 packed"},
        {885, 672, 1770, 1344, 0, "885x672 -> x2 upscale"},
        {885, 672, 2655, 2016, 0, "885x672 -> x3 upscale"},
        {2655, 2016, 885, 672, 0, "2655x2016 -> /3 downscale"},
        {1770, 1344, 885, 672, 0, "1770x1344 -> /2 downscale"},
    };
    for (size_t ci = 0; ci < sizeof(cases) / sizeof(cases[0]); ci++) {
        int sw = cases[ci].sw, sh = cases[ci].sh, dw = cases[ci].dw, dh = cases[ci].dh;
        int sstride = sw + cases[ci].pad / 4;
        int dstride = dw;
        uint32_t *src = malloc((size_t) sstride * sh * 4);
        uint32_t *store = malloc((size_t) sw * sh * 4);
        uint32_t *dst = malloc((size_t) dstride * dh * 4);
        uint32_t *ref = malloc((size_t) dstride * dh * 4);
        for (int i = 0; i < sstride * sh; i++) src[i] = 0xff000000u | (uint32_t) (i * 2654435761u >> 8);
        struct ctx x = { src, store, dst, sw, sh, sstride, 1, dw, dh, dstride };
        ref_generic(src, sw, sh, sstride, 1, ref, dw, dh, dstride);
        printf("-- %s (src %dx%d dst %dx%d) --\n", cases[ci].name, sw, sh, dw, dh);
        struct cand cands[10];
        int nc = 0;
        cands[nc++] = (struct cand) { "hist storecopy+blit", call_hist };
        cands[nc++] = (struct cand) { "generic scalar (P-A)", call_generic };
        if (dw == sw && dh == sh) {
            cands[nc++] = (struct cand) { "unscaled xrgb branchless", call_unscaled };
#ifdef HAVE_NEON
            cands[nc++] = (struct cand) { "unscaled xrgb NEON", call_neon };
#endif
        }
        if (dw > sw && dh > sh) {
            cands[nc++] = (struct cand) { "upscale fixed direct", call_up_direct };
            cands[nc++] = (struct cand) { "upscale fixed temp-row", call_up_temp };
            cands[nc++] = (struct cand) { "upscale switch direct", call_up_switch_direct };
            cands[nc++] = (struct cand) { "upscale switch temp", call_up_switch_temp };
            cands[nc++] = (struct cand) { "upscale bresenham", call_up_bres };
            if (dw == 2 * sw && dh == 2 * sh) {
                cands[nc++] = (struct cand) { "up2 replicate direct", call_up2_direct };
                cands[nc++] = (struct cand) { "up2 replicate temp", call_up2_temp };
            }
        }
        if (sw > dw && sh > dh && sw % dw == 0 && sh % dh == 0 && sw / dw == sh / dh) {
            cands[nc++] = (struct cand) { "downscale stepping", call_down };
        }
        int iters = (dw * dh > 2000000) ? 40 : 60;
        bench_multi(cands, nc, &x, ref, iters);
        free(src); free(store); free(dst); free(ref);
    }
    return 0;
}
