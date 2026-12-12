/*
 * B-contact minimal: vkCreateInstance + vkEnumeratePhysicalDevices only.
 * NO vkCreateDevice, NO pipeline, NO GPU allocation, NO submission.
 * Properties are read-only queries on enumerated physical devices.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define CHECK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { \
    fprintf(stderr, "%s -> VkResult %d (%s)\n", #x, _r, #x); return 1; } } while (0)

static const char *devtype(VkPhysicalDeviceType t) {
    switch (t) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "INTEGRATED_GPU";
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "DISCRETE_GPU";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "VIRTUAL_GPU";
    case VK_PHYSICAL_DEVICE_TYPE_CPU: return "CPU";
    default: return "OTHER";
    }
}

static int has_ext(VkPhysicalDevice pd, const char *name) {
    uint32_t n = 0;
    if (vkEnumerateDeviceExtensionProperties(pd, NULL, &n, NULL) != VK_SUCCESS || n == 0)
        return 0;
    VkExtensionProperties *e = calloc(n, sizeof(*e));
    if (!e) return 0;
    int found = 0;
    if (vkEnumerateDeviceExtensionProperties(pd, NULL, &n, e) == VK_SUCCESS) {
        for (uint32_t i = 0; i < n; i++)
            if (strcmp(e[i].extensionName, name) == 0) { found = 1; break; }
    }
    free(e);
    return found;
}

int main(void) {
    uint32_t loader_version = 0;
    VkResult vr = vkEnumerateInstanceVersion(&loader_version);
    printf("vkEnumerateInstanceVersion -> %d, loader=%u.%u.%u\n", vr,
           VK_VERSION_MAJOR(loader_version), VK_VERSION_MINOR(loader_version),
           VK_VERSION_PATCH(loader_version));

    VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "ruraam-xclipse-b-contact-enumerate",
        .applicationVersion = 1,
        .pEngineName = "none",
        .engineVersion = 1,
        .apiVersion = VK_API_VERSION_1_3,
    };
    VkInstanceCreateInfo ici = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app,
    };
    VkInstance inst = VK_NULL_HANDLE;
    vr = vkCreateInstance(&ici, NULL, &inst);
    printf("vkCreateInstance -> %d (%s)\n", vr, vr == VK_SUCCESS ? "VK_SUCCESS" : "failure");
    if (vr != VK_SUCCESS) return 2;

    uint32_t count = 0;
    vr = vkEnumeratePhysicalDevices(inst, &count, NULL);
    printf("vkEnumeratePhysicalDevices(count) -> %d count=%u\n", vr, count);
    if (vr != VK_SUCCESS) { vkDestroyInstance(inst, NULL); return 3; }
    if (count == 0) { vkDestroyInstance(inst, NULL); return 4; }

    VkPhysicalDevice *pds = calloc(count, sizeof(*pds));
    if (!pds) { vkDestroyInstance(inst, NULL); return 5; }
    vr = vkEnumeratePhysicalDevices(inst, &count, pds);
    printf("vkEnumeratePhysicalDevices(list) -> %d count=%u\n", vr, count);
    if (vr != VK_SUCCESS) { free(pds); vkDestroyInstance(inst, NULL); return 6; }

    for (uint32_t i = 0; i < count; i++) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(pds[i], &p);
        printf("dev[%u] name=%s type=%s api=%u.%u.%u vendor=0x%04x device=0x%04x driver=0x%08x\n",
               i, p.deviceName, devtype(p.deviceType),
               VK_VERSION_MAJOR(p.apiVersion), VK_VERSION_MINOR(p.apiVersion),
               VK_VERSION_PATCH(p.apiVersion),
               p.vendorID, p.deviceID, p.driverVersion);

        if (has_ext(pds[i], VK_EXT_PHYSICAL_DEVICE_DRM_EXTENSION_NAME)) {
            VkPhysicalDeviceDrmPropertiesEXT drm = {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRM_PROPERTIES_EXT,
            };
            VkPhysicalDeviceProperties2 p2 = {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
                .pNext = &drm,
            };
            vkGetPhysicalDeviceProperties2(pds[i], &p2);
            printf("dev[%u] drm hasPrimary=%u %lld:%lld hasRender=%u %lld:%lld\n",
                   i, drm.hasPrimary, (long long)drm.primaryMajor, (long long)drm.primaryMinor,
                   drm.hasRender, (long long)drm.renderMajor, (long long)drm.renderMinor);
        } else {
            printf("dev[%u] VK_EXT_physical_device_drm absent\n", i);
        }
    }

    free(pds);
    vkDestroyInstance(inst, NULL);
    printf("vkDestroyInstance -> done\n");
    return 0;
}
