/*
 * B-contact program: instance, enumeration, device create/destroy.
 * NO submission, NO swapchain, NO compute, NO render.
 *
 * This file is compiled during B-prep but MUST NOT be run before the
 * explicit B-contact authorization.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define CHECK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { \
    fprintf(stderr, "%s -> VkResult %d\n", #x, _r); return 1; } } while (0)

int main(void) {
    VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "ruraam-xclipse-b-contact",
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
    CHECK(vkCreateInstance(&ici, NULL, &inst));

    uint32_t count = 0;
    CHECK(vkEnumeratePhysicalDevices(inst, &count, NULL));
    printf("vkEnumeratePhysicalDevices count=%u\n", count);
    if (count == 0) {
        vkDestroyInstance(inst, NULL);
        return 2;
    }
    VkPhysicalDevice *pds = calloc(count, sizeof(*pds));
    if (!pds) return 3;
    CHECK(vkEnumeratePhysicalDevices(inst, &count, pds));

    for (uint32_t i = 0; i < count; i++) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(pds[i], &p);
        printf("dev[%u] name=%s type=%d api=%u.%u.%u vendor=0x%04x device=0x%04x driver=0x%08x\n",
               i, p.deviceName, p.deviceType,
               VK_VERSION_MAJOR(p.apiVersion), VK_VERSION_MINOR(p.apiVersion),
               VK_VERSION_PATCH(p.apiVersion),
               p.vendorID, p.deviceID, p.driverVersion);
    }

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(pds[0], &props);
    uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pds[0], &qcount, NULL);
    VkQueueFamilyProperties *q = calloc(qcount ? qcount : 1, sizeof(*q));
    if (!q) return 4;
    vkGetPhysicalDeviceQueueFamilyProperties(pds[0], &qcount, q);
    uint32_t family = UINT32_MAX;
    for (uint32_t i = 0; i < qcount; i++) {
        printf("queue[%u] flags=0x%x count=%u\n", i, q[i].queueFlags, q[i].queueCount);
        if ((q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && family == UINT32_MAX)
            family = i;
    }
    free(q);
    if (family == UINT32_MAX) {
        fprintf(stderr, "no graphics queue\n");
        vkDestroyInstance(inst, NULL);
        return 5;
    }

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = family,
        .queueCount = 1,
        .pQueuePriorities = &prio,
    };
    VkDeviceCreateInfo dci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &qci,
    };
    VkDevice dev = VK_NULL_HANDLE;
    VkResult r = vkCreateDevice(pds[0], &dci, NULL, &dev);
    printf("vkCreateDevice -> %d (%s)\n", r, r == VK_SUCCESS ? "VK_SUCCESS" : "failure");
    if (r == VK_SUCCESS)
        vkDestroyDevice(dev, NULL);

    free(pds);
    vkDestroyInstance(inst, NULL);
    printf("instance destroyed\n");
    return r == VK_SUCCESS ? 0 : 6;
}
