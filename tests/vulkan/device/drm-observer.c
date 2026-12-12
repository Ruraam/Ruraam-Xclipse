#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <amdgpu_drm.h>

static int (*next_ioctl)(int, unsigned long, ...);

__attribute__((constructor)) static void load_ioctl(void)
{
    next_ioctl = (int (*)(int, unsigned long, ...))dlsym(RTLD_NEXT, "ioctl");
    if (!next_ioctl) {
        dprintf(STDERR_FILENO, "GUARD: glibc ioctl unavailable\n");
        _Exit(79);
    }
    dprintf(STDERR_FILENO, "GUARD: ioctl observer active\n");
}

/* AArch64 passes the optional third ioctl argument verbatim in x2. The
 * distinct C identifier avoids a variadic read for requests with no argument. */
int observe_ioctl(int fd, unsigned long request, void *arg) __asm__("ioctl");

int observe_ioctl(int fd, unsigned long request, void *arg)
{
    const unsigned int number = _IOC_NR(request);
    const bool drm = _IOC_TYPE(request) == DRM_IOCTL_BASE;
    if (drm && (number == DRM_COMMAND_BASE + DRM_AMDGPU_CS ||
                number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ ||
                number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ_SIGNAL ||
                number == DRM_COMMAND_BASE + DRM_AMDGPU_USERQ_WAIT)) {
        dprintf(STDERR_FILENO, "GUARD: blocked submit/user queue ioctl fd=%d request=0x%lx\n", fd, request);
        _Exit(80);
    }

    const bool gem_create = request == DRM_IOCTL_AMDGPU_GEM_CREATE && arg;
    const union drm_amdgpu_gem_create *buffer = arg;
    const uint64_t size = gem_create ? buffer->in.bo_size : 0;
    const uint64_t domain = gem_create ? buffer->in.domains : 0;
    const uint64_t flags = gem_create ? buffer->in.domain_flags : 0;
    const int result = next_ioctl(fd, request, arg);
    const int saved_errno = errno;
    const int error = result < 0 ? saved_errno : 0;

    if (request == DRM_IOCTL_AMDGPU_INFO && arg) {
        const struct drm_amdgpu_info *info = arg;
        uint32_t words[4];
        memcpy(words, &info->query_hw_ip, sizeof(words));
        dprintf(STDERR_FILENO,
                "INFO fd=%d query=0x%02x size=%u args=%08x,%08x,%08x,%08x rc=%d errno=%d\n",
                fd, info->query, info->return_size, words[0], words[1], words[2], words[3], result, error);
    } else if (gem_create) {
        dprintf(STDERR_FILENO,
                "GEM_CREATE fd=%d handle=%u size=%" PRIu64 " domain=0x%" PRIx64 " flags=0x%" PRIx64 " rc=%d errno=%d\n",
                fd, result == 0 ? buffer->out.handle : 0, size, domain, flags, result, error);
    }

    if (drm && (error == EIO || error == ENODEV || error == ETIMEDOUT || error == EACCES || error == EPERM)) {
        dprintf(STDERR_FILENO, "GUARD: critical ioctl failure fd=%d request=0x%lx errno=%d\n", fd, request, error);
        _Exit(81);
    }

    errno = saved_errno;
    return result;
}
