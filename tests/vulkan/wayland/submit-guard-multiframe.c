#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#include <amdgpu_drm.h>

static atomic_uint render_count;
static atomic_uint present_count;
static atomic_bool render_armed;
static atomic_bool present_armed;
static unsigned int max_frames = 120;
static int (*next_ioctl)(int, unsigned long, ...);

__attribute__((constructor)) static void load_ioctl(void)
{
    next_ioctl = (int (*)(int, unsigned long, ...))dlsym(RTLD_NEXT, "ioctl");
    if (!next_ioctl) {
        dprintf(STDERR_FILENO, "GUARD: glibc ioctl unavailable\n");
        _Exit(79);
    }
    const char *env = getenv("GUARD_MAX_FRAMES");
    if (env && *env) {
        char *end = NULL;
        unsigned long v = strtoul(env, &end, 10);
        if (!end || *end || v == 0 || v > 1000) {
            dprintf(STDERR_FILENO, "GUARD: bad GUARD_MAX_FRAMES\n");
            _Exit(79);
        }
        max_frames = (unsigned int)v;
    }
    dprintf(STDERR_FILENO, "GUARD: multiframe active max_frames=%u (render+present per frame)\n", max_frames);
}

bool offscreen_arm_submit(void)
{
    bool expected = false;
    return atomic_compare_exchange_strong(&render_armed, &expected, true);
}
bool offscreen_submit_consumed(void) { return atomic_load(&render_count) > 0; }
bool wayland_arm_present(void)
{
    bool expected = false;
    return atomic_compare_exchange_strong(&present_armed, &expected, true);
}

/* AArch64 passes the optional third ioctl argument verbatim in x2. */
int guarded_ioctl(int fd, unsigned long request, void *arg) __asm__("ioctl");
int guarded_ioctl(int fd, unsigned long request, void *arg)
{
    const unsigned int number = _IOC_NR(request);
    const bool drm = _IOC_TYPE(request) == DRM_IOCTL_BASE;
    const bool submit = drm && number == DRM_COMMAND_BASE + DRM_AMDGPU_CS;
    const bool userq = drm && (number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ ||
                               number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ_SIGNAL ||
                               number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ_WAIT);

    if (userq) {
        dprintf(STDERR_FILENO, "GUARD: blocked user queue ioctl request=0x%lx\n", request);
        _Exit(80);
    }

    const char *phase = NULL;
    unsigned int frame = 0;
    if (submit) {
        unsigned int r = atomic_load(&render_count);
        unsigned int p = atomic_load(&present_count);
        if (!atomic_load(&render_armed)) {
            dprintf(STDERR_FILENO, "GUARD: blocked unarmed command submission\n");
            _Exit(80);
        }
        struct stat node;
        if (request != DRM_IOCTL_AMDGPU_CS || !arg || fstat(fd, &node) != 0 || !S_ISCHR(node.st_mode) ||
            major(node.st_rdev) != 226 || minor(node.st_rdev) != 128) {
            dprintf(STDERR_FILENO, "GUARD: blocked unexpected command submission target fd=%d\n", fd);
            _Exit(80);
        }
        /* Allow up to max_frames*2 CS total (render + optional WSI copy per frame), only on 226:128. */
        unsigned int total = r + p;
        if (total >= max_frames * 2) {
            dprintf(STDERR_FILENO, "GUARD: blocked CS beyond limit total=%u max_frames=%u\n", total, max_frames);
            _Exit(80);
        }
        phase = "cs";
        frame = total;
        atomic_store(&render_count, r + 1); /* use render_count as total counter */
        const union drm_amdgpu_cs *cs = arg;
        dprintf(STDERR_FILENO, "CS begin phase=%s frame=%u fd=%d node=226:128 ctx=%u chunks=%u\n", phase, frame, fd, cs->in.ctx_id, cs->in.num_chunks);
    }

    const int result = next_ioctl(fd, request, arg);
    const int saved_errno = errno;
    const int error = result < 0 ? saved_errno : 0;
    if (submit) {
        const union drm_amdgpu_cs *cs = arg;
        dprintf(STDERR_FILENO, "CS end phase=%s frame=%u rc=%d errno=%d sequence=%" PRIu64 "\n", phase, frame, result, error, result == 0 ? (uint64_t)cs->out.handle : 0);
        if (result != 0) _Exit(81);
    }

    if (drm && (error == EIO || error == ENODEV || error == ETIMEDOUT || error == EACCES || error == EPERM ||
                error == ECANCELED || error == ENODATA)) {
        dprintf(STDERR_FILENO, "GUARD: critical ioctl failure fd=%d request=0x%lx errno=%d\n", fd, request, error);
        _Exit(81);
    }
    errno = saved_errno;
    return result;
}
