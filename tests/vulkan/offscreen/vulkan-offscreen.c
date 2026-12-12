#define _POSIX_C_SOURCE 200809L
#include <dlfcn.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <amdgpu_drm.h>
#include <vulkan/vulkan.h>

enum { WIDTH = 64, HEIGHT = 64, CHANNELS = 4, PIXEL_BYTES = WIDTH * HEIGHT * CHANNELS };
static const uint8_t expected[CHANNELS] = {0x12, 0x34, 0x56, 0xff};
static const uint64_t fence_timeout_ns = 2000000000ull;

struct probe {
    VkInstance instance;
    VkDevice device;
    VkImage image;
    VkBuffer readback;
    VkDeviceMemory memory;
    VkCommandPool pool;
    VkFence fence;
    void *mapped;
    bool host_coherent;
    VkDeviceSize readback_offset;
};

static uint64_t time_ns(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0) {
        perror("clock_gettime");
        _Exit(20);
    }
    return (uint64_t)time.tv_sec * 1000000000u + time.tv_nsec;
}

static bool result_ok(const char *operation, uint64_t start, VkResult result)
{
    const char *description = result == VK_SUCCESS ? "VK_SUCCESS" :
                              result == VK_TIMEOUT ? "VK_TIMEOUT" :
                              result == VK_ERROR_DEVICE_LOST ? "VK_ERROR_DEVICE_LOST" : "VULKAN_FAILURE";
    printf("RESULT %s=%d %s elapsed_ns=%" PRIu64 "\n", operation, result, description, time_ns() - start);
    if (result == VK_ERROR_DEVICE_LOST)
        _Exit(24);
    return result == VK_SUCCESS;
}

#define CHECK(call) do { \
    const uint64_t start = time_ns(); \
    if (!result_ok(#call, start, (call))) \
        return false; \
} while (0)

static VkDeviceSize max_size(VkDeviceSize first, VkDeviceSize second)
{
    return first > second ? first : second;
}

static VkDeviceSize align_up(VkDeviceSize size, VkDeviceSize alignment)
{
    return (size + alignment - 1) & ~(alignment - 1);
}

static uint32_t find_host_memory(const VkPhysicalDeviceMemoryProperties *properties, uint32_t compatible)
{
    int best_score = -1;
    uint32_t best = UINT32_MAX;
    for (uint32_t i = 0; i < properties->memoryTypeCount; ++i) {
        const VkMemoryPropertyFlags flags = properties->memoryTypes[i].propertyFlags;
        if (!(compatible & (1u << i)) || !(flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) ||
            flags & (VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD | VK_MEMORY_PROPERTY_DEVICE_UNCACHED_BIT_AMD))
            continue;
        const int score = 2 * !!(flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) +
                          !!(flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

static bool prepare_memory(struct probe *p, VkPhysicalDevice physical, const VkPhysicalDeviceLimits *limits)
{
    const VkImageCreateInfo image = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_R8G8B8A8_UINT,
        .extent = {WIDTH, HEIGHT, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkImageFormatProperties format;
    CHECK(vkGetPhysicalDeviceImageFormatProperties(physical, image.format, image.imageType, image.tiling,
                                                    image.usage, 0, &format));
    if (format.maxExtent.width < WIDTH || format.maxExtent.height < HEIGHT ||
        !(format.sampleCounts & VK_SAMPLE_COUNT_1_BIT))
        return false;
    CHECK(vkCreateImage(p->device, &image, NULL, &p->image));
    const VkBufferCreateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = PIXEL_BYTES,
        .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    CHECK(vkCreateBuffer(p->device, &buffer, NULL, &p->readback));

    const VkImageMemoryRequirementsInfo2 image_query = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2, .image = p->image,
    };
    const VkBufferMemoryRequirementsInfo2 buffer_query = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2, .buffer = p->readback,
    };
    VkMemoryDedicatedRequirements image_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryDedicatedRequirements buffer_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 image_memory = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = &image_dedication};
    VkMemoryRequirements2 buffer_memory = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = &buffer_dedication};
    vkGetImageMemoryRequirements2(p->device, &image_query, &image_memory);
    vkGetBufferMemoryRequirements2(p->device, &buffer_query, &buffer_memory);
    const VkMemoryRequirements image_req = image_memory.memoryRequirements;
    const VkMemoryRequirements buffer_req = buffer_memory.memoryRequirements;
    printf("REQUIREMENTS image=%" PRIu64 " image_alignment=%" PRIu64 " image_types=0x%x image_dedicated=%u "
           "buffer=%" PRIu64 " buffer_alignment=%" PRIu64 " buffer_types=0x%x buffer_dedicated=%u "
           "granularity=%" PRIu64 " atom_size=%" PRIu64 "\n", image_req.size, image_req.alignment,
           image_req.memoryTypeBits, image_dedication.requiresDedicatedAllocation, buffer_req.size,
           buffer_req.alignment, buffer_req.memoryTypeBits, buffer_dedication.requiresDedicatedAllocation,
           limits->bufferImageGranularity, limits->nonCoherentAtomSize);

    VkPhysicalDeviceMemoryProperties properties;
    vkGetPhysicalDeviceMemoryProperties(physical, &properties);
    const uint32_t type = find_host_memory(&properties, image_req.memoryTypeBits & buffer_req.memoryTypeBits);
    if (type == UINT32_MAX || image_dedication.requiresDedicatedAllocation || buffer_dedication.requiresDedicatedAllocation) {
        fputs("ERROR shared host-visible allocation unavailable\n", stderr);
        return false;
    }
    const VkMemoryPropertyFlags flags = properties.memoryTypes[type].propertyFlags;
    p->host_coherent = (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    VkDeviceSize alignment = max_size(limits->bufferImageGranularity, buffer_req.alignment);
    if (!p->host_coherent)
        alignment = max_size(alignment, limits->nonCoherentAtomSize);
    p->readback_offset = align_up(image_req.size, alignment);

    const VkMemoryAllocateInfo allocation = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = p->readback_offset + buffer_req.size,
        .memoryTypeIndex = type,
    };
    printf("ALLOCATION count=1 requested_bytes=%" PRIu64 " image_offset=0 readback_offset=%" PRIu64
           " type=%u heap=%u flags=0x%x\n", allocation.allocationSize, p->readback_offset, type,
           properties.memoryTypes[type].heapIndex, flags);
    CHECK(vkAllocateMemory(p->device, &allocation, NULL, &p->memory));
    CHECK(vkBindImageMemory(p->device, p->image, p->memory, 0));
    CHECK(vkBindBufferMemory(p->device, p->readback, p->memory, p->readback_offset));
    CHECK(vkMapMemory(p->device, p->memory, 0, VK_WHOLE_SIZE, 0, &p->mapped));
    memset((uint8_t *)p->mapped + p->readback_offset, 0xa5, PIXEL_BYTES);
    if (!p->host_coherent) {
        const VkMappedMemoryRange readback = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = p->memory, .offset = p->readback_offset, .size = VK_WHOLE_SIZE,
        };
        CHECK(vkFlushMappedMemoryRanges(p->device, 1, &readback));
    }
    return true;
}

static bool record_commands(struct probe *p, uint32_t family, VkCommandBuffer *commands)
{
    const uint64_t start = time_ns();
    const VkCommandPoolCreateInfo pool = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        .queueFamilyIndex = family,
    };
    CHECK(vkCreateCommandPool(p->device, &pool, NULL, &p->pool));
    const VkCommandBufferAllocateInfo allocation = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = p->pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1,
    };
    CHECK(vkAllocateCommandBuffers(p->device, &allocation, commands));
    const VkCommandBufferBeginInfo begin = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    CHECK(vkBeginCommandBuffer(*commands, &begin));

    VkImageMemoryBarrier transition = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->image,
        .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1},
    };
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &transition);
    const VkClearColorValue color = {.uint32 = {expected[0], expected[1], expected[2], expected[3]}};
    vkCmdClearColorImage(*commands, p->image, transition.newLayout, &color, 1, &transition.subresourceRange);

    transition.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    transition.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    transition.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    transition.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &transition);

    const VkBufferImageCopy copy = {
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent = {WIDTH, HEIGHT, 1},
    };
    vkCmdCopyImageToBuffer(*commands, p->image, transition.newLayout, p->readback, 1, &copy);
    const VkBufferMemoryBarrier readback = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = p->readback, .size = PIXEL_BYTES,
    };
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
                         0, 0, NULL, 1, &readback, 0, NULL);
    CHECK(vkEndCommandBuffer(*commands));
    printf("RECORD clear=123456ff image=%ux%u format=R8G8B8A8_UINT readback_bytes=%u elapsed_ns=%" PRIu64 "\n",
           WIDTH, HEIGHT, PIXEL_BYTES, time_ns() - start);
    return true;
}

static bool verify_pixels(struct probe *p, const char *output)
{
    const uint64_t start = time_ns();
    if (!p->host_coherent) {
        const VkMappedMemoryRange readback = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = p->memory, .offset = p->readback_offset, .size = VK_WHOLE_SIZE,
        };
        CHECK(vkInvalidateMappedMemoryRanges(p->device, 1, &readback));
    }
    const uint8_t *pixels = (const uint8_t *)p->mapped + p->readback_offset;
    uint32_t bad_pixels = 0;
    for (uint32_t i = 0; i < WIDTH * HEIGHT; ++i) {
        const uint8_t *pixel = pixels + i * CHANNELS;
        if (memcmp(pixel, expected, sizeof(expected)) != 0 && bad_pixels++ == 0)
            fprintf(stderr, "MISMATCH first_x=%u first_y=%u got=%02x%02x%02x%02x expected=123456ff\n",
                    i % WIDTH, i / WIDTH, pixel[0], pixel[1], pixel[2], pixel[3]);
    }
    printf("VERIFY pixels=%u match=%u mismatch=%u bytes=%u elapsed_ns=%" PRIu64 "\n", WIDTH * HEIGHT,
           WIDTH * HEIGHT - bad_pixels, bad_pixels, PIXEL_BYTES, time_ns() - start);
    FILE *file = fopen(output, "wb");
    if (!file) {
        perror("fopen readback");
        return false;
    }
    const size_t written = fwrite(pixels, 1, PIXEL_BYTES, file);
    const int close_status = fclose(file);
    if (written != PIXEL_BYTES || close_status != 0) {
        fputs("ERROR incomplete readback artifact\n", stderr);
        return false;
    }
    return bad_pixels == 0;
}

static uint32_t graphics_family(VkPhysicalDevice physical)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, NULL);
    if (!count)
        return UINT32_MAX;
    VkQueueFamilyProperties *families = calloc(count, sizeof(*families));
    if (!families)
        return UINT32_MAX;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families);
    uint32_t chosen = UINT32_MAX;
    for (uint32_t i = 0; i < count; ++i) {
        if (families[i].queueCount && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
            chosen = i;
            break;
        }
    }
    free(families);
    return chosen;
}

static bool run_probe(struct probe *p, const char *pixels_file, bool (*arm)(void), bool (*consumed)(void))
{
    uint32_t version = 0;
    CHECK(vkEnumerateInstanceVersion(&version));
    if (version < VK_API_VERSION_1_4)
        return false;
    const VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Ruraam Xclipse offscreen clear",
        .apiVersion = VK_API_VERSION_1_4,
    };
    const VkInstanceCreateInfo instance = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    CHECK(vkCreateInstance(&instance, NULL, &p->instance));

    uint32_t count = 0;
    CHECK(vkEnumeratePhysicalDevices(p->instance, &count, NULL));
    if (count != 1)
        return false;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    CHECK(vkEnumeratePhysicalDevices(p->instance, &count, &physical));
    if (count != 1 || !physical)
        return false;

    VkPhysicalDeviceDrmPropertiesEXT drm = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRM_PROPERTIES_EXT};
    VkPhysicalDeviceDriverProperties driver = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES, .pNext = &drm};
    VkPhysicalDeviceProperties2 properties = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &driver};
    vkGetPhysicalDeviceProperties2(physical, &properties);
    printf("TARGET name=%s driver=%s vendor=0x%x device=0x%x render=%" PRId64 ":%" PRId64 " api=%u.%u.%u\n",
           properties.properties.deviceName, driver.driverName, properties.properties.vendorID,
           properties.properties.deviceID, drm.renderMajor, drm.renderMinor, VK_API_VERSION_MAJOR(version),
           VK_API_VERSION_MINOR(version), VK_API_VERSION_PATCH(version));
    if (driver.driverID != VK_DRIVER_ID_MESA_RADV || properties.properties.vendorID != 0x144d ||
        properties.properties.deviceID != 0x73a0 || !drm.hasRender || drm.renderMajor != 226 ||
        drm.renderMinor != 128 || !strstr(properties.properties.deviceName, "MAGELLAN CARL"))
        return false;

    const uint32_t family = graphics_family(physical);
    if (family == UINT32_MAX)
        return false;
    const float priority = 1.0f;
    const VkDeviceQueueCreateInfo queue_create = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = family,
        .queueCount = 1, .pQueuePriorities = &priority,
    };
    const VkDeviceCreateInfo device = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &queue_create,
    };
    CHECK(vkCreateDevice(physical, &device, NULL, &p->device));
    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(p->device, family, 0, &queue);
    printf("QUEUE family=%u index=0 nonnull=%d\n", family, queue != VK_NULL_HANDLE);
    if (!queue || !prepare_memory(p, physical, &properties.properties.limits))
        return false;

    VkCommandBuffer commands = VK_NULL_HANDLE;
    if (!record_commands(p, family, &commands))
        return false;
    const VkFenceCreateInfo fence = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    CHECK(vkCreateFence(p->device, &fence, NULL, &p->fence));
    const VkSubmitInfo submit = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &commands,
    };

    if (!arm()) {
        fputs("ERROR submission guard could not be armed\n", stderr);
        return false;
    }
    printf("SUBMIT vulkan_call=1 command_buffers=1 fence_timeout_ns=%" PRIu64 "\n", fence_timeout_ns);
    uint64_t start = time_ns();
    if (!result_ok("vkQueueSubmit", start, vkQueueSubmit(queue, 1, &submit, p->fence)))
        _Exit(21);
    start = time_ns();
    if (!result_ok("vkWaitForFences", start, vkWaitForFences(p->device, 1, &p->fence, VK_TRUE, fence_timeout_ns)))
        _Exit(22);
    if (!consumed()) {
        fputs("ERROR expected kernel command submission was not observed\n", stderr);
        _Exit(23);
    }
    return verify_pixels(p, pixels_file);
}

static void release_probe(struct probe *p)
{
    if (p->device) {
        if (p->mapped)
            vkUnmapMemory(p->device, p->memory);
        vkDestroyFence(p->device, p->fence, NULL);
        vkDestroyCommandPool(p->device, p->pool, NULL);
        vkDestroyBuffer(p->device, p->readback, NULL);
        vkDestroyImage(p->device, p->image, NULL);
        vkFreeMemory(p->device, p->memory, NULL);
        vkDestroyDevice(p->device, NULL);
        puts("RESULT vkDestroyDevice=done");
    }
    if (p->instance) {
        vkDestroyInstance(p->instance, NULL);
        puts("RESULT vkDestroyInstance=done");
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    bool (*arm)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_arm_submit");
    bool (*consumed)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_submit_consumed");
    if (!arm || !consumed) {
        fputs("ERROR missing submission guard\n", stderr);
        return 3;
    }
    if (strcmp(argv[1], "--guard-check") == 0) {
        /* This FD cannot reach a device even if the guard is absent. */
        ioctl(-1, DRM_IOCTL_AMDGPU_CS, NULL);
        return 4;
    }

    setvbuf(stdout, NULL, _IOLBF, 0);
    const uint64_t start = time_ns();
    struct probe probe = {0};
    const bool success = run_probe(&probe, argv[1], arm, consumed);
    release_probe(&probe);
    printf("RUN success=%d elapsed_ns=%" PRIu64 "\n", success, time_ns() - start);
    return success ? 0 : 1;
}
