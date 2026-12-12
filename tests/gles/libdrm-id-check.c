/*
 * Z4-B2: sonde d'identification libdrm (AUCUN rendu, aucune soumission).
 * Verifie drmGetDevice2 / drmGetDevices2 / DRM_NODE_RENDER / dev_t /
 * identite Xclipse, avec les retours reels de libdrm (rien n'est falsifie).
 * Usage: libdrm-id-check [/dev/dri/renderD128]
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

#include <xf86drm.h>
#include "amdgpu_drm.h"

static const char *node_name(int t) {
    switch (t) {
    case DRM_NODE_PRIMARY: return "PRIMARY";
    case DRM_NODE_CONTROL: return "CONTROL";
    case DRM_NODE_RENDER: return "RENDER";
    default: return "?";
    }
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "/dev/dri/renderD128";
    int fd = open(path, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror("open");
        return 2;
    }
    struct stat st;
    memset(&st, 0, sizeof(st));
    int have_stat = fstat(fd, &st) == 0;
    printf("NODE path=%s open=ok", path);
    if (have_stat)
        printf(" fstat_chr=%d major=%d minor=%d", (int)S_ISCHR(st.st_mode),
               (int)major(st.st_rdev), (int)minor(st.st_rdev));
    printf("\n");

    drmVersionPtr ver = drmGetVersion(fd);
    if (ver) {
        printf("DRM_VERSION name=%s version=%d.%d.%d desc=%s\n",
               ver->name ? ver->name : "(null)", ver->version_major,
               ver->version_minor, ver->version_patchlevel,
               ver->desc ? ver->desc : "(null)");
        drmFreeVersion(ver);
    } else {
        printf("DRM_VERSION=(null)\n");
    }

    struct drm_amdgpu_info req;
    struct drm_amdgpu_info_device devinfo;
    memset(&req, 0, sizeof(req));
    memset(&devinfo, 0, sizeof(devinfo));
    req.query = AMDGPU_INFO_DEV_INFO;
    req.return_pointer = (uintptr_t)&devinfo;
    req.return_size = sizeof(devinfo);
    if (ioctl(fd, DRM_IOCTL_AMDGPU_INFO, &req) == 0) {
        printf("AMDGPU_INFO device_id=0x%x vendor_amdgpu=0x144d_expected pci_rev=0x%x\n",
               devinfo.device_id, devinfo.pci_rev);
        printf("IDENTITY_XCCLIPSE=%d\n", devinfo.device_id == 0x73a0);
    } else {
        printf("AMDGPU_INFO ioctl failed\n");
        printf("IDENTITY_XCCLIPSE=0\n");
    }

    char *devname = drmGetDeviceNameFromFd2(fd);
    printf("DEVICE_NAME_FROM_FD=%s\n", devname ? devname : "(null)");
    free(devname);

    drmDevicePtr dev = NULL;
    int ret = drmGetDevice2(fd, 0, &dev);
    printf("drmGetDevice2 ret=%d\n", ret);
    int render_capable = 0;
    if (ret == 0 && dev) {
        printf(" DEVICE bustype=%d available_nodes=0x%x\n", dev->bustype, dev->available_nodes);
        if (dev->bustype == DRM_BUS_PLATFORM && dev->businfo.platform) {
            printf(" PLATFORM fullname=%s\n", dev->businfo.platform->fullname);
            if (dev->deviceinfo.platform && dev->deviceinfo.platform->compatible) {
                for (int i = 0; dev->deviceinfo.platform->compatible[i]; i++)
                    printf(" PLATFORM compatible[%d]=%s\n", i,
                           dev->deviceinfo.platform->compatible[i]);
            }
        }
        for (int i = 0; i < DRM_NODE_MAX; i++) {
            if (dev->available_nodes & (1 << i)) {
                struct stat nst;
                const char *np = dev->nodes[i];
                int ok = np && stat(np, &nst) == 0;
                printf(" NODE %s path=%s stat_ok=%d", node_name(i), np ? np : "(null)", ok);
                if (ok)
                    printf(" major=%d minor=%d chr=%d", (int)major(nst.st_rdev),
                           (int)minor(nst.st_rdev), (int)S_ISCHR(nst.st_mode));
                printf("\n");
            }
        }
        render_capable = (dev->available_nodes & (1 << DRM_NODE_RENDER)) != 0;
        drmFreeDevice(&dev);
    }
    printf("RENDER_CAPABLE=%d\n", render_capable);

    drmDevicePtr devs[64];
    memset(devs, 0, sizeof(devs));
    int n = drmGetDevices2(0, devs, 64);
    printf("drmGetDevices2 count=%d\n", n);
    int enum_match = 0;
    for (int i = 0; i < n && i < 64; i++) {
        if (!devs[i])
            continue;
        printf(" ENUM[%d] bustype=%d available_nodes=0x%x", i, devs[i]->bustype,
               devs[i]->available_nodes);
        if (devs[i]->bustype == DRM_BUS_PLATFORM && devs[i]->businfo.platform)
            printf(" fullname=%s", devs[i]->businfo.platform->fullname);
        printf("\n");
        if ((devs[i]->available_nodes & (1 << DRM_NODE_RENDER)) && have_stat) {
            struct stat nst;
            const char *np = devs[i]->nodes[DRM_NODE_RENDER];
            if (np && stat(np, &nst) == 0 && nst.st_rdev == st.st_rdev) {
                enum_match = 1;
                printf(" ENUM[%d] render dev_t MATCHES opened node (%s)\n", i, np);
            }
        }
        drmFreeDevice(&devs[i]);
    }
    printf("ENUMERATES_XCCLIPSE_RENDER=%d\n", enum_match);
    printf("VERDICT render_capable=%d enumerates_match=%d\n", render_capable, enum_match);

    close(fd);
    return 0;
}
