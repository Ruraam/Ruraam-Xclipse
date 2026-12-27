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

static uint32_t swizzle_px(uint32_t p, uint32_t alpha_mask) {
    uint32_t v = p | alpha_mask;
    return (v & 0xff00ff00u) | ((v & 0xffu) << 16) | ((v >> 16) & 0xffu);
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
            drow[x] = swizzle_px(srow[srcX], alpha_mask);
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
            d[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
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
            uint32_t p = srow[srcX] | alpha_mask;
            drow[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
        }
    }
}

static void fast_unscaled_xrgb(const uint32_t *src, int sw, int sh, int sstride_px,
                               uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d = dst + (size_t) y * dstride_px;
        for (int x = 0; x < sw; x++) {
            uint32_t p = s[x] | 0xff000000u;
            d[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
        }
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
            ((uint32_t *) d)[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
        }
    }
}
#endif

static inline uint32_t swz(uint32_t p) {
    return (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
}

/* x2: swizzle+duplicate while building the first dst row, memcpy to the repeat row */
static void up2_once(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (2 * y) * dstride_px;
        uint32_t *d1 = d0 + dstride_px;
        for (int x = 0; x < sw; x++) {
            uint32_t v = swz(s[x] | 0xff000000u);
            d0[2 * x] = v;
            d0[2 * x + 1] = v;
        }
        memcpy(d1, d0, (size_t) sw * 2 * 4);
    }
}

/* x3: same idea */
static void up3_once(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (3 * y) * dstride_px;
        for (int x = 0; x < sw; x++) {
            uint32_t v = swz(s[x] | 0xff000000u);
            d0[3 * x] = v;
            d0[3 * x + 1] = v;
            d0[3 * x + 2] = v;
        }
        memcpy(d0 + dstride_px, d0, (size_t) sw * 3 * 4);
        memcpy(d0 + 2 * dstride_px, d0, (size_t) sw * 3 * 4);
    }
}

/* x3 with 64-bit stores */
static void up3_u64(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (3 * y) * dstride_px;
        for (int x = 0; x < sw; x++) {
            uint32_t v = swz(s[x] | 0xff000000u);
            uint64_t pair = ((uint64_t) v << 32) | v;
            memcpy(&d0[3 * x], &pair, 8);
            d0[3 * x + 2] = v;
        }
        memcpy(d0 + dstride_px, d0, (size_t) sw * 3 * 4);
        memcpy(d0 + 2 * dstride_px, d0, (size_t) sw * 3 * 4);
    }
}

/* integer downscale /3 by stepping */
static void down3_step(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    (void) sw; (void) sh;
    int dw = dstride_px;
    int dh = 0;
    /* dst height derived by caller blocks; use global-free approach: rows = sh/3 when divisible */
    dh = sh / 3;
    for (int y = 0; y < dh; y++) {
        const uint32_t *s = src + (size_t) (3 * y) * sstride_px;
        uint32_t *d = dst + (size_t) y * dstride_px;
        for (int x = 0; x < dw; x++) d[x] = swz(s[3 * x] | 0xff000000u);
    }
}

#ifdef HAVE_NEON
/* x2 NEON: tbl swizzle 4px, zip with itself to duplicate lanes */
static void up2_neon(const uint32_t *src, int sw, int sh, int sstride_px, uint32_t *dst, int dstride_px) {
    static const uint8_t idx[16] = {2,1,0,3, 6,5,4,7, 10,9,8,11, 14,13,12,15};
    uint8x16_t shuffle = vld1q_u8(idx);
    uint32x4_t alpha = vdupq_n_u32(0xff000000u);
    for (int y = 0; y < sh; y++) {
        const uint32_t *s = src + (size_t) y * sstride_px;
        uint32_t *d0 = dst + (size_t) (2 * y) * dstride_px;
        uint32_t *d1 = d0 + dstride_px;
        int x = 0;
        for (; x + 4 <= sw; x += 4) {
            uint32x4_t v = vorrq_u32(vld1q_u32(s + x), alpha);
            uint32x4_t swd = (uint32x4_t) vqtbl1q_u8((uint8x16_t) v, shuffle);
            uint32x4_t lo, hi;
            lo = vzip1q_u32(swd, swd);
            hi = vzip2q_u32(swd, swd);
            vst1q_u32(d0 + 2 * x, lo);
            vst1q_u32(d0 + 2 * x + 4, hi);
        }
        for (; x < sw; x++) {
            uint32_t v = swz(s[x] | 0xff000000u);
            d0[2 * x] = v;
            d0[2 * x + 1] = v;
        }
        memcpy(d1, d0, (size_t) sw * 2 * 4);
    }
}
#endif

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

static void call_hist(void *c) { struct ctx *x = c; hist_storecopy(x->src, x->sw, x->sh, x->sstride, x->format, x->store); hist_blit(x->store, x->sw, x->sh, x->dst, x->dw, x->dh, x->dstride); }
static void call_generic(void *c) { struct ctx *x = c; fast_generic(x->src, x->sw, x->sh, x->sstride, x->format, x->dst, x->dw, x->dh, x->dstride); }
static void call_unscaled(void *c) { struct ctx *x = c; fast_unscaled_xrgb(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
#ifdef HAVE_NEON
static void call_neon(void *c) { struct ctx *x = c; fast_unscaled_xrgb_neon(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_up2_neon(void *c) { struct ctx *x = c; up2_neon(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
#endif
static void call_up2(void *c) { struct ctx *x = c; up2_once(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_up3(void *c) { struct ctx *x = c; up3_once(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_up3u64(void *c) { struct ctx *x = c; up3_u64(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }
static void call_down3(void *c) { struct ctx *x = c; down3_step(x->src, x->sw, x->sh, x->sstride, x->dst, x->dstride); }

static void bench(const char *label, bench_fn fn, struct ctx *x, const uint32_t *ref, int check, int iters) {
    long *times = malloc(sizeof(long) * iters);
    for (int i = 0; i < 5; i++) fn(x);
    for (int i = 0; i < iters; i++) {
        double t0 = now_ms();
        fn(x);
        times[i] = (long) ((now_ms() - t0) * 1000);
    }
    qsort(times, iters, sizeof(long), cmp_long);
    long med = times[iters / 2];
    long p95 = times[(int) (iters * 0.95)];
    long p99 = times[(int) (iters * 0.99)];
    int ok = 1;
    if (check) {
        size_t bytes = (size_t) x->dw * x->dh * 4;
        ok = memcmp(x->dst, ref, bytes) == 0;
    }
    double mpix = (double) x->dw * x->dh / 1e6;
    printf("%-28s med=%7.3fms p95=%7.3fms p99=%7.3fms  %7.1f Mpx/s(dst)  %s\n",
           label, med / 1000.0, p95 / 1000.0, p99 / 1000.0,
           mpix / (med / 1000000.0), ok ? "PIXELS-OK" : "MISMATCH");
    free(times);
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
        struct ctx xr = x; xr.dst = ref;
        ref_generic(src, sw, sh, sstride, 1, ref, dw, dh, dstride);
        printf("-- %s (src %dx%d dst %dx%d) --\n", cases[ci].name, sw, sh, dw, dh);
        bench("hist storecopy+blit", call_hist, &x, ref, 1, 60);
        bench("generic scalar (P-A)", call_generic, &x, ref, 1, 60);
        if (dw == sw && dh == sh) {
            bench("unscaled xrgb branchless", call_unscaled, &x, ref, 1, 60);
#ifdef HAVE_NEON
            bench("unscaled xrgb NEON", call_neon, &x, ref, 1, 60);
#endif
        }
        if (dw == 2 * sw && dh == 2 * sh) {
            bench("up2 build-once+memcpy", call_up2, &x, ref, 1, 60);
#ifdef HAVE_NEON
            bench("up2 NEON zip", call_up2_neon, &x, ref, 1, 60);
#endif
        }
        if (dw == 3 * sw && dh == 3 * sh) {
            bench("up3 build-once+memcpy", call_up3, &x, ref, 1, 60);
            bench("up3 u64 stores", call_up3u64, &x, ref, 1, 60);
        }
        if (sw == 3 * dw && sh == 3 * dh) {
            bench("down3 stepping", call_down3, &x, ref, 1, 60);
        }
        free(src); free(store); free(dst); free(ref);
    }
    return 0;
}
