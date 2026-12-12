/*
 * B-sysfs probe: libdrm enumeration and render-node classification only.
 * No Vulkan, no AMDGPU ioctl, no submission, no allocation.
 * The only device open is O_RDONLY on /dev/dri/renderD128 for drmGetNodeTypeFromFd().
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <xf86drm.h>

static const char *bustype_name(int t) {
    switch (t) {
    case DRM_BUS_PCI: return "PCI";
    case DRM_BUS_USB: return "USB";
    case DRM_BUS_PLATFORM: return "PLATFORM";
    case DRM_BUS_HOST1X: return "HOST1X";
    default: return "?";
    }
}

int main(void) {
    drmDevicePtr devs[8] = {0};
    errno = 0;
    int n = drmGetDevices2(0, devs, 8);
    printf("drmGetDevices2=%d errno=%d (%s)\n", n, errno, strerror(errno));
    for (int i = 0; i < n && i < 8; i++) {
        drmDevicePtr d = devs[i];
        printf("  dev[%d] bustype=%d (%s) available_nodes=0x%x",
               i, d->bustype, bustype_name(d->bustype), d->available_nodes);
        for (int j = 0; j < DRM_NODE_MAX; j++)
            if (d->available_nodes & (1 << j))
                printf(" node[%d]=%s", j, d->nodes[j] ? d->nodes[j] : "(null)");
        printf("\n");
        if (d->bustype == DRM_BUS_PLATFORM && d->businfo.platform)
            printf("    platform.fullname=%s\n", d->businfo.platform->fullname);
        if (d->bustype == DRM_BUS_PCI && d->businfo.pci)
            printf("    pci=%04x:%02x:%02x.%x\n",
                   d->businfo.pci->domain, d->businfo.pci->bus,
                   d->businfo.pci->dev, d->businfo.pci->func);
        drmFreeDevice(&devs[i]);
    }

    struct stat st;
    if (stat("/dev/dri/renderD128", &st) != 0) {
        printf("stat renderD128: %s\n", strerror(errno));
        return 1;
    }
    drmDevicePtr one = NULL;
    errno = 0;
    int r = drmGetDeviceFromDevId(st.st_rdev, 0, &one);
    printf("drmGetDeviceFromDevId(renderD128)=%d errno=%d (%s)\n",
           r, errno, strerror(errno));
    if (one) drmFreeDevice(&one);

    int fd = open("/dev/dri/renderD128", O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        printf("open renderD128 O_RDONLY: %s\n", strerror(errno));
        return 1;
    }
    errno = 0;
    int type = drmGetNodeTypeFromFd(fd);
    printf("drmGetNodeTypeFromFd(renderD128)=%d (%s) errno=%d (%s)\n",
           type, type == DRM_NODE_RENDER ? "RENDER" :
                 type == DRM_NODE_PRIMARY ? "PRIMARY" :
                 type == DRM_NODE_CONTROL ? "CONTROL" : "?", errno, strerror(errno));
    close(fd);
    return 0;
}
