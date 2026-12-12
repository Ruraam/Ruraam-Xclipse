#include <stdbool.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <amdgpu_drm.h>
#include <vulkan/vulkan.h>

static bool has_extension(const VkExtensionProperties *extensions, uint32_t count, const char *name)
{
    for (uint32_t i = 0; i < count; ++i) {
        if (strcmp(extensions[i].extensionName, name) == 0)
            return true;
    }
    return false;
}

static bool result_ok(const char *operation, VkResult result)
{
    printf("RESULT %s=%d\n", operation, result);
    return result == VK_SUCCESS;
}

static bool list_extensions(VkPhysicalDevice physical, VkExtensionProperties **extensions, uint32_t *count)
{
    const char *scope = physical ? "DEVICE" : "INSTANCE";
    VkResult result = physical ? vkEnumerateDeviceExtensionProperties(physical, NULL, count, NULL)
                               : vkEnumerateInstanceExtensionProperties(NULL, count, NULL);
    if (result != VK_SUCCESS || *count == 0)
        return false;
    *extensions = calloc(*count, sizeof(**extensions));
    if (!*extensions)
        return false;
    result = physical ? vkEnumerateDeviceExtensionProperties(physical, NULL, count, *extensions)
                      : vkEnumerateInstanceExtensionProperties(NULL, count, *extensions);
    if (result != VK_SUCCESS)
        return false;
    printf("%s_EXTENSIONS count=%u\n", scope, *count);
    for (uint32_t i = 0; i < *count; ++i)
        printf("%s_EXTENSION %s %u\n", scope, (*extensions)[i].extensionName, (*extensions)[i].specVersion);
    return true;
}

static void dump_features(VkPhysicalDevice physical, uint32_t api,
                          const VkExtensionProperties *extensions, uint32_t extension_count)
{
    VkPhysicalDeviceFeatures2 base = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    vkGetPhysicalDeviceFeatures2(physical, &base);
#define FEATURE(type, field, object) printf("FEATURE %s.%s=%u\n", type, #field, (object).field)
#include "feature-queries.inc"
#undef FEATURE
}

static uint32_t dump_queues(VkPhysicalDevice physical, bool global_priority, bool video)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties2(physical, &count, NULL);
    printf("QUEUE_FAMILIES count=%u\n", count);
    if (!count)
        return UINT32_MAX;

    VkQueueFamilyProperties2 *properties = calloc(count, sizeof(*properties));
    VkQueueFamilyGlobalPriorityProperties *priorities = calloc(count, sizeof(*priorities));
    VkQueueFamilyVideoPropertiesKHR *codecs = calloc(count, sizeof(*codecs));
    uint32_t graphics_family = UINT32_MAX;
    if (!properties || !priorities || !codecs)
        goto done;

    for (uint32_t i = 0; i < count; ++i) {
        codecs[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_VIDEO_PROPERTIES_KHR;
        priorities[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_GLOBAL_PRIORITY_PROPERTIES;
        priorities[i].pNext = video ? &codecs[i] : NULL;
        properties[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
        properties[i].pNext = global_priority ? (void *)&priorities[i] : video ? (void *)&codecs[i] : NULL;
    }

    vkGetPhysicalDeviceQueueFamilyProperties2(physical, &count, properties);
    for (uint32_t i = 0; i < count; ++i) {
        const VkQueueFamilyProperties q = properties[i].queueFamilyProperties;
        printf("QUEUE family=%u count=%u flags=0x%x timestamp_bits=%u granularity=%ux%ux%u",
               i, q.queueCount, q.queueFlags, q.timestampValidBits, q.minImageTransferGranularity.width,
               q.minImageTransferGranularity.height, q.minImageTransferGranularity.depth);
        if (video)
            printf(" video_codecs=0x%x", codecs[i].videoCodecOperations);
        if (global_priority) {
            printf(" priorities=");
            for (uint32_t p = 0; p < priorities[i].priorityCount; ++p)
                printf("%s%d", p ? "," : "", priorities[i].priorities[p]);
        }
        puts("");
        if (graphics_family == UINT32_MAX && q.queueCount && (q.queueFlags & VK_QUEUE_GRAPHICS_BIT))
            graphics_family = i;
    }

done:
    free(codecs);
    free(priorities);
    free(properties);
    return graphics_family;
}

static void dump_memory(VkPhysicalDevice physical, bool memory_budget)
{
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT,
    };
    VkPhysicalDeviceMemoryProperties2 memory = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,
        .pNext = memory_budget ? &budget : NULL,
    };
    vkGetPhysicalDeviceMemoryProperties2(physical, &memory);
    const VkPhysicalDeviceMemoryProperties *p = &memory.memoryProperties;
    for (uint32_t i = 0; i < p->memoryHeapCount; ++i) {
        printf("HEAP index=%u size=%" PRIu64 " flags=0x%x", i, p->memoryHeaps[i].size, p->memoryHeaps[i].flags);
        if (memory_budget)
            printf(" budget=%" PRIu64 " usage=%" PRIu64, budget.heapBudget[i], budget.heapUsage[i]);
        puts("");
    }
    for (uint32_t i = 0; i < p->memoryTypeCount; ++i)
        printf("MEMORY_TYPE index=%u heap=%u flags=0x%x\n", i, p->memoryTypes[i].heapIndex,
               p->memoryTypes[i].propertyFlags);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--guard-check") == 0) {
        /* An invalid FD guarantees that this check cannot reach a device. */
        ioctl(-1, DRM_IOCTL_AMDGPU_CS, NULL);
        return 78;
    }

    setvbuf(stdout, NULL, _IOLBF, 0);
    const uint32_t target_api = VK_API_VERSION_1_4;
    uint32_t loader = 0;
    if (!result_ok("vkEnumerateInstanceVersion", vkEnumerateInstanceVersion(&loader)) || loader < target_api)
        return 1;

    printf("LOADER api=%u.%u.%u\n", VK_API_VERSION_MAJOR(loader), VK_API_VERSION_MINOR(loader),
           VK_API_VERSION_PATCH(loader));
    const VkApplicationInfo application = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Ruraam Xclipse logical device probe",
        .apiVersion = target_api,
    };
    const VkInstanceCreateInfo instance_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &application,
    };
    VkInstance instance;
    if (!result_ok("vkCreateInstance", vkCreateInstance(&instance_info, NULL, &instance)))
        return 2;

    int status = 3;
    VkExtensionProperties *extensions = NULL;
    uint32_t extension_count = 0;
    if (!list_extensions(VK_NULL_HANDLE, &extensions, &extension_count))
        goto destroy_instance;
    free(extensions);
    extensions = NULL;

    fputs("PHASE enumerate\n", stderr);
    uint32_t count = 0;
    if (!result_ok("vkEnumeratePhysicalDevices/count", vkEnumeratePhysicalDevices(instance, &count, NULL)) || count != 1)
        goto destroy_instance;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    if (!result_ok("vkEnumeratePhysicalDevices/list", vkEnumeratePhysicalDevices(instance, &count, &physical)) ||
        count != 1 || !physical || !list_extensions(physical, &extensions, &extension_count))
        goto destroy_instance;

    fputs("PHASE inventory\n", stderr);
    if (!has_extension(extensions, extension_count, VK_EXT_PHYSICAL_DEVICE_DRM_EXTENSION_NAME))
        goto destroy_instance;
    VkPhysicalDeviceDrmPropertiesEXT drm = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRM_PROPERTIES_EXT};
    VkPhysicalDeviceDriverProperties driver = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES, .pNext = &drm};
    VkPhysicalDeviceProperties2 properties = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &driver};
    vkGetPhysicalDeviceProperties2(physical, &properties);
    const VkPhysicalDeviceProperties p = properties.properties;
    printf("DEVICE name=%s type=%d vendor=0x%04x device=0x%04x api=%u.%u.%u driver_id=%d driver_name=%s driver_info=%s\n",
           p.deviceName, p.deviceType, p.vendorID, p.deviceID, VK_API_VERSION_MAJOR(p.apiVersion),
           VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion), driver.driverID,
           driver.driverName, driver.driverInfo);
    printf("DRM has_primary=%u primary=%" PRId64 ":%" PRId64 " has_render=%u render=%" PRId64 ":%" PRId64 "\n",
           drm.hasPrimary, drm.primaryMajor, drm.primaryMinor, drm.hasRender, drm.renderMajor, drm.renderMinor);
    if (driver.driverID != VK_DRIVER_ID_MESA_RADV || p.vendorID != 0x144d || p.deviceID != 0x73a0 ||
        !drm.hasRender || drm.renderMajor != 226 || drm.renderMinor != 128 || !strstr(p.deviceName, "MAGELLAN CARL"))
        goto destroy_instance;

    dump_features(physical, p.apiVersion, extensions, extension_count);
    const uint32_t family = dump_queues(physical, p.apiVersion >= VK_API_VERSION_1_4 ||
                                      has_extension(extensions, extension_count, VK_KHR_GLOBAL_PRIORITY_EXTENSION_NAME),
                                      has_extension(extensions, extension_count, VK_KHR_VIDEO_QUEUE_EXTENSION_NAME));
    dump_memory(physical, has_extension(extensions, extension_count, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME));
    if (family == UINT32_MAX)
        goto destroy_instance;

    const float priority = 1.0f;
    const VkDeviceQueueCreateInfo queue_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = family,
        .queueCount = 1,
        .pQueuePriorities = &priority,
    };
    const VkDeviceCreateInfo device_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
    };
    VkDevice device = VK_NULL_HANDLE;
    fputs("PHASE create-device\n", stderr);
    printf("DEVICE_REQUEST family=%u queues=1 queue_priority=1.0 extensions=0 optional_features=0\n", family);
    status = 4;
    if (!result_ok("vkCreateDevice", vkCreateDevice(physical, &device_info, NULL, &device)))
        goto destroy_instance;

    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, family, 0, &queue);
    printf("RESULT vkGetDeviceQueue family=%u index=0 nonnull=%d\n", family, queue != VK_NULL_HANDLE);
    fputs("PHASE destroy-device\n", stderr);
    vkDestroyDevice(device, NULL);
    puts("RESULT vkDestroyDevice=done");
    status = queue ? 0 : 5;

destroy_instance:
    free(extensions);
    fputs("PHASE destroy-instance\n", stderr);
    vkDestroyInstance(instance, NULL);
    puts("RESULT vkDestroyInstance=done");
    return status;
}
