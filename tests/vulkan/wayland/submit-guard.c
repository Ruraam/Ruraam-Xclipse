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

enum submit_state { UNARMED, RENDER_ARMED, RENDER_USED, PRESENT_ARMED, PRESENT_USED };
static atomic_uint state;
static int (*next_ioctl)(int, unsigned long, ...);

__attribute__((constructor)) static void load_ioctl(void)
{
    next_ioctl = (int (*)(int, unsigned long, ...))dlsym(RTLD_NEXT, "ioctl");
    if (!next_ioctl) {
        dprintf(STDERR_FILENO, "GUARD: glibc ioctl unavailable\n");
        _Exit(79);
    }
    dprintf(STDERR_FILENO, "GUARD: one render and at most one WSI copy active\n");
}

bool offscreen_arm_submit(void)
{
    unsigned int previous = UNARMED;
    return atomic_compare_exchange_strong(&state, &previous, RENDER_ARMED);
}

bool offscreen_submit_consumed(void)
{
    return atomic_load(&state) >= RENDER_USED;
}

bool wayland_arm_present(void)
{
    unsigned int previous = RENDER_USED;
    return atomic_compare_exchange_strong(&state, &previous, PRESENT_ARMED);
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
    if (submit) {
        unsigned int previous = atomic_load(&state);
        if ((previous != RENDER_ARMED && previous != PRESENT_ARMED) ||
            !atomic_compare_exchange_strong(&state, &previous, previous + 1)) {
            dprintf(STDERR_FILENO, "GUARD: blocked unarmed or repeated command submission state=%u\n", previous);
            _Exit(80);
        }
        struct stat node;
        if (request != DRM_IOCTL_AMDGPU_CS || !arg || fstat(fd, &node) != 0 || !S_ISCHR(node.st_mode) ||
            major(node.st_rdev) != 226 || minor(node.st_rdev) != 128) {
            dprintf(STDERR_FILENO, "GUARD: blocked unexpected command submission target fd=%d\n", fd);
            _Exit(80);
        }
        const union drm_amdgpu_cs *cs = arg;
        phase = previous == RENDER_ARMED ? "render" : "wsi-copy";
        dprintf(STDERR_FILENO, "CS begin phase=%s fd=%d node=226:128 ctx=%u chunks=%u\n", phase, fd, cs->in.ctx_id,
                cs->in.num_chunks);
    }

    const int result = next_ioctl(fd, request, arg);
    const int saved_errno = errno;
    const int error = result < 0 ? saved_errno : 0;
    if (submit) {
        const union drm_amdgpu_cs *cs = arg;
        dprintf(STDERR_FILENO, "CS end phase=%s rc=%d errno=%d sequence=%" PRIu64 "\n", phase, result, error,
                result == 0 ? (uint64_t)cs->out.handle : 0);
        if (result != 0)
            _Exit(81);
    }

    if (drm && (error == EIO || error == ENODEV || error == ETIMEDOUT || error == EACCES || error == EPERM ||
                error == ECANCELED || error == ENODATA)) {
        dprintf(STDERR_FILENO, "GUARD: critical ioctl failure fd=%d request=0x%lx errno=%d\n", fd, request, error);
        _Exit(81);
    }
    errno = saved_errno;
    return result;
}
