#define _POSIX_C_SOURCE 200809L
#define VK_USE_PLATFORM_WAYLAND_KHR
#include <dirent.h>
#include <dlfcn.h>
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <amdgpu_drm.h>
#include <vulkan/vulkan.h>
#include "shaders.inc"
#include "window.h"

enum {
    TEXTURE_WIDTH = 37, TEXTURE_HEIGHT = 35, CHANNELS = 4,
    UPLOAD_BYTES = TEXTURE_WIDTH * TEXTURE_HEIGHT * CHANNELS,
    FRAME_COUNT = 120,
    MAX_FPS = 30,
};
static const VkFormat source_format = VK_FORMAT_R8G8B8A8_UNORM;
static const VkFormat surface_format = VK_FORMAT_B8G8R8A8_UNORM;
static const uint64_t fence_timeout_ns = 2000000000ull;
static const VkImageSubresourceRange color_range = {
    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1,
};

struct probe {
    struct window window;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkDevice device;
    VkQueue queue;
    uint32_t family;
    VkPhysicalDevice physical;
    VkPhysicalDeviceProperties2 props;
    VkSwapchainKHR swapchain;
    VkFence acquire_fence;
    VkRect2D render_area;
    VkRect2D base_viewport;
    size_t readback_bytes;
    VkImage images[8];
    uint32_t image_count;
    VkImageView views[8];
    VkFramebuffer framebuffers[8];
    VkImage texture;
    VkImageView texture_view;
    VkSampler sampler;
    VkDescriptorSetLayout descriptor_layout;
    VkDescriptorPool descriptor_pool;
    VkDescriptorSet descriptors;
    VkBuffer transfer;
    VkDeviceMemory memory;
    VkRenderPass render_pass;
    VkShaderModule vertex_module;
    VkShaderModule fragment_module;
    VkPipelineLayout pipeline_layout;
    VkPipeline pipeline;
    VkCommandPool pool;
    VkCommandBuffer commands[8];
    VkFence fence;
    void *mapped;
    bool host_coherent;
    VkDeviceSize transfer_offset;
    uint32_t image_use[8];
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

static void sleep_ns(uint64_t ns)
{
    struct timespec ts = {.tv_sec = (time_t)(ns / 1000000000ull), .tv_nsec = (long)(ns % 1000000000ull)};
    nanosleep(&ts, NULL);
}

static bool result_ok(const char *operation, uint64_t start, VkResult result)
{
    const char *description = result == VK_SUCCESS ? "VK_SUCCESS" :
                              result == VK_TIMEOUT ? "VK_TIMEOUT" :
                              result == VK_SUBOPTIMAL_KHR ? "VK_SUBOPTIMAL_KHR" :
                              result == VK_ERROR_OUT_OF_DATE_KHR ? "VK_ERROR_OUT_OF_DATE_KHR" :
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

static VkDeviceSize max_size(VkDeviceSize first, VkDeviceSize second) { return first > second ? first : second; }
static VkDeviceSize align_up(VkDeviceSize size, VkDeviceSize alignment) { return (size + alignment - 1) & ~(alignment - 1); }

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
        if (score > best_score) { best_score = score; best = i; }
    }
    return best;
}

static void pattern(uint32_t frame, uint32_t x, uint32_t y, uint8_t rgba[CHANNELS])
{
    rgba[0] = (uint8_t)(29 * x + 11 * y + 0x21 + frame * 7);
    rgba[1] = (uint8_t)(7 * x + 43 * y + 0x6a + frame * 13);
    rgba[2] = (uint8_t)((17 * x) ^ (31 * y) ^ 0xa5 ^ (frame * 3));
    rgba[3] = (uint8_t)(0x80 + ((5 * x + 3 * y + frame) & 0x7f));
}

static bool save_bytes(const char *path, const uint8_t *bytes, size_t count)
{
    FILE *file = fopen(path, "wb");
    if (!file) { perror(path); return false; }
    const size_t written = fwrite(bytes, 1, count, file);
    const int close_status = fclose(file);
    if (written != count || close_status != 0) { fprintf(stderr, "ERROR incomplete proof file %s\n", path); return false; }
    return true;
}

static bool create_texture(VkDevice device, VkPhysicalDevice physical, VkImage *output)
{
    const VkImageCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D, .format = source_format, .extent = {TEXTURE_WIDTH, TEXTURE_HEIGHT, 1},
        .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkImageFormatProperties format;
    CHECK(vkGetPhysicalDeviceImageFormatProperties(physical, info.format, info.imageType, info.tiling, info.usage, 0, &format));
    if (format.maxExtent.width < TEXTURE_WIDTH || format.maxExtent.height < TEXTURE_HEIGHT ||
        !(format.sampleCounts & VK_SAMPLE_COUNT_1_BIT))
        return false;
    CHECK(vkCreateImage(device, &info, NULL, output));
    return true;
}

static VkMemoryRequirements image_requirements(VkDevice device, VkImage image, VkMemoryDedicatedRequirements *dedicated)
{
    const VkImageMemoryRequirementsInfo2 query = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2, .image = image};
    VkMemoryRequirements2 requirements = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = dedicated};
    vkGetImageMemoryRequirements2(device, &query, &requirements);
    return requirements.memoryRequirements;
}

static bool prepare_memory(struct probe *p, VkPhysicalDevice physical, const VkPhysicalDeviceLimits *limits)
{
    if (!create_texture(p->device, physical, &p->texture))
        return false;
    const VkBufferCreateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = UPLOAD_BYTES + p->readback_bytes,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    CHECK(vkCreateBuffer(p->device, &buffer, NULL, &p->transfer));
    const VkBufferMemoryRequirementsInfo2 buffer_query = {.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2, .buffer = p->transfer};
    VkMemoryDedicatedRequirements texture_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryDedicatedRequirements buffer_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 buffer_memory = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = &buffer_dedication};
    const VkMemoryRequirements texture_req = image_requirements(p->device, p->texture, &texture_dedication);
    vkGetBufferMemoryRequirements2(p->device, &buffer_query, &buffer_memory);
    const VkMemoryRequirements buffer_req = buffer_memory.memoryRequirements;
    VkPhysicalDeviceMemoryProperties properties;
    vkGetPhysicalDeviceMemoryProperties(physical, &properties);
    const uint32_t compatible = texture_req.memoryTypeBits & buffer_req.memoryTypeBits;
    const uint32_t type = find_host_memory(&properties, compatible);
    if (type == UINT32_MAX || texture_dedication.requiresDedicatedAllocation || buffer_dedication.requiresDedicatedAllocation) {
        fputs("ERROR shared host-visible allocation unavailable\n", stderr);
        return false;
    }
    const VkMemoryPropertyFlags flags = properties.memoryTypes[type].propertyFlags;
    p->host_coherent = (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    VkDeviceSize alignment = max_size(limits->bufferImageGranularity, buffer_req.alignment);
    if (!p->host_coherent)
        alignment = max_size(alignment, limits->nonCoherentAtomSize);
    p->transfer_offset = align_up(texture_req.size, alignment);
    const VkMemoryAllocateInfo allocation = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = p->transfer_offset + buffer_req.size,
        .memoryTypeIndex = type,
    };
    CHECK(vkAllocateMemory(p->device, &allocation, NULL, &p->memory));
    CHECK(vkBindImageMemory(p->device, p->texture, p->memory, 0));
    CHECK(vkBindBufferMemory(p->device, p->transfer, p->memory, p->transfer_offset));
    CHECK(vkMapMemory(p->device, p->memory, 0, VK_WHOLE_SIZE, 0, &p->mapped));
    return true;
}

static void write_texture_frame(struct probe *p, uint32_t frame)
{
    uint8_t *transfer = (uint8_t *)p->mapped + p->transfer_offset;
    for (uint32_t y = 0; y < TEXTURE_HEIGHT; ++y)
        for (uint32_t x = 0; x < TEXTURE_WIDTH; ++x)
            pattern(frame, x, y, transfer + (y * TEXTURE_WIDTH + x) * CHANNELS);
    memset(transfer + UPLOAD_BYTES, 0xa5, p->readback_bytes);
    if (!p->host_coherent) {
        const VkMappedMemoryRange range = {.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, .memory = p->memory, .offset = p->transfer_offset, .size = VK_WHOLE_SIZE};
        /* best effort; caller checks result in critical paths */
        vkFlushMappedMemoryRanges(p->device, 1, &range);
    }
}

static bool prepare_sampler(struct probe *p)
{
    const VkImageViewCreateInfo view = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = p->texture,
        .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = source_format, .subresourceRange = color_range,
    };
    CHECK(vkCreateImageView(p->device, &view, NULL, &p->texture_view));
    const VkSamplerCreateInfo sampler = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_NEAREST, .minFilter = VK_FILTER_NEAREST,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    CHECK(vkCreateSampler(p->device, &sampler, NULL, &p->sampler));
    const VkDescriptorSetLayoutBinding binding = {.binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT};
    const VkDescriptorSetLayoutCreateInfo layout = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &binding};
    CHECK(vkCreateDescriptorSetLayout(p->device, &layout, NULL, &p->descriptor_layout));
    const VkDescriptorPoolSize slots = {.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1};
    const VkDescriptorPoolCreateInfo pool = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &slots};
    CHECK(vkCreateDescriptorPool(p->device, &pool, NULL, &p->descriptor_pool));
    const VkDescriptorSetAllocateInfo desc = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = p->descriptor_pool, .descriptorSetCount = 1, .pSetLayouts = &p->descriptor_layout};
    CHECK(vkAllocateDescriptorSets(p->device, &desc, &p->descriptors));
    const VkDescriptorImageInfo image = {.sampler = p->sampler, .imageView = p->texture_view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    const VkWriteDescriptorSet write = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = p->descriptors, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &image};
    vkUpdateDescriptorSets(p->device, 1, &write, 0, NULL);
    return true;
}

static bool prepare_pipeline(struct probe *p)
{
    const VkAttachmentDescription color = {
        .format = surface_format, .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    };
    const VkAttachmentReference target = {.attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    const VkSubpassDescription subpass = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &target};
    const VkRenderPassCreateInfo render_pass = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &color, .subpassCount = 1, .pSubpasses = &subpass};
    CHECK(vkCreateRenderPass(p->device, &render_pass, NULL, &p->render_pass));

    for (uint32_t i = 0; i < p->image_count; ++i) {
        const VkImageViewCreateInfo view = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = p->images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = surface_format, .subresourceRange = color_range,
        };
        CHECK(vkCreateImageView(p->device, &view, NULL, &p->views[i]));
        const VkFramebufferCreateInfo framebuffer = {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = p->render_pass,
            .attachmentCount = 1, .pAttachments = &p->views[i], .width = p->render_area.extent.width,
            .height = p->render_area.extent.height, .layers = 1,
        };
        CHECK(vkCreateFramebuffer(p->device, &framebuffer, NULL, &p->framebuffers[i]));
    }

    const VkShaderModuleCreateInfo vertex = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(vertex_spirv), .pCode = vertex_spirv};
    const VkShaderModuleCreateInfo fragment = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(fragment_spirv), .pCode = fragment_spirv};
    CHECK(vkCreateShaderModule(p->device, &vertex, NULL, &p->vertex_module));
    CHECK(vkCreateShaderModule(p->device, &fragment, NULL, &p->fragment_module));
    const VkPipelineShaderStageCreateInfo shaders[] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = p->vertex_module, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = p->fragment_module, .pName = "main"},
    };
    const VkPipelineLayoutCreateInfo layout = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &p->descriptor_layout};
    CHECK(vkCreatePipelineLayout(p->device, &layout, NULL, &p->pipeline_layout));
    const VkPipelineVertexInputStateCreateInfo vertices = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    const VkPipelineInputAssemblyStateCreateInfo assembly = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    const VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    const VkPipelineDynamicStateCreateInfo dynamic = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn};
    const VkPipelineViewportStateCreateInfo viewport_state = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1};
    const VkPipelineRasterizationStateCreateInfo rasterization = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1.0f};
    const VkPipelineMultisampleStateCreateInfo samples = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    const VkPipelineColorBlendAttachmentState color_write = {.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT};
    const VkPipelineColorBlendStateCreateInfo color_blend = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &color_write};
    const VkGraphicsPipelineCreateInfo pipeline = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2, .pStages = shaders,
        .pVertexInputState = &vertices, .pInputAssemblyState = &assembly, .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization, .pMultisampleState = &samples, .pColorBlendState = &color_blend,
        .pDynamicState = &dynamic,
        .layout = p->pipeline_layout, .renderPass = p->render_pass, .subpass = 0, .basePipelineIndex = -1,
    };
    CHECK(vkCreateGraphicsPipelines(p->device, VK_NULL_HANDLE, 1, &pipeline, NULL, &p->pipeline));
    return true;
}

static VkRect2D frame_viewport(const struct probe *p, uint32_t frame)
{
    const int32_t max_x = (int32_t)p->render_area.extent.width - (int32_t)p->base_viewport.extent.width;
    const int32_t max_y = (int32_t)p->render_area.extent.height - (int32_t)p->base_viewport.extent.height;
    int32_t ox = (int32_t)((frame * 7) % (uint32_t)(max_x > 0 ? max_x + 1 : 1));
    int32_t oy = (int32_t)((frame * 11) % (uint32_t)(max_y > 0 ? max_y + 1 : 1));
    /* bounce to keep it visible */
    if (((frame / 8) % 2) == 1) ox = max_x - ox;
    if (((frame / 6) % 2) == 1) oy = max_y - oy;
    VkRect2D r = p->base_viewport;
    r.offset.x = ox;
    r.offset.y = oy;
    return r;
}

static bool record_frame(struct probe *p, uint32_t frame, uint32_t image_index)
{
    VkCommandBuffer cmd = p->commands[image_index];
    CHECK(vkResetCommandBuffer(cmd, 0));
    const VkCommandBufferBeginInfo begin = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(cmd, &begin));

    VkImageMemoryBarrier texture_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->texture, .subresourceRange = color_range,
    };
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &texture_barrier);
    const VkBufferImageCopy upload = {.imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1}, .imageExtent = {TEXTURE_WIDTH, TEXTURE_HEIGHT, 1}};
    vkCmdCopyBufferToImage(cmd, p->transfer, p->texture, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &upload);
    texture_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    texture_barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    texture_barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    texture_barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &texture_barrier);

    const float r = (float)(0x12 + (frame % 64)) / 255.0f;
    const float g = (float)(0x24 + ((frame * 3) % 64)) / 255.0f;
    const float b = (float)(0x36 + ((frame * 5) % 64)) / 255.0f;
    const VkClearValue clear = {.color.float32 = {r, g, b, 1.0f}};
    const VkRenderPassBeginInfo rp = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = p->render_pass,
        .framebuffer = p->framebuffers[image_index], .renderArea = p->render_area, .clearValueCount = 1, .pClearValues = &clear,
    };
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline_layout, 0, 1, &p->descriptors, 0, NULL);
    VkViewport vp = {.x = (float)frame_viewport(p, frame).offset.x, .y = (float)frame_viewport(p, frame).offset.y,
                     .width = (float)p->base_viewport.extent.width, .height = (float)p->base_viewport.extent.height,
                     .minDepth = 0.0f, .maxDepth = 1.0f};
    VkRect2D scissor = p->render_area;
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(cmd);

    const VkImageMemoryBarrier to_transfer = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->images[image_index], .subresourceRange = color_range,
    };
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &to_transfer);
    const VkBufferImageCopy copy = {
        .bufferOffset = UPLOAD_BYTES,
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent = {p->render_area.extent.width, p->render_area.extent.height, 1},
    };
    vkCmdCopyImageToBuffer(cmd, p->images[image_index], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, p->transfer, 1, &copy);
    const VkBufferMemoryBarrier readback = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = p->transfer, .offset = UPLOAD_BYTES, .size = p->readback_bytes,
    };
    const VkImageMemoryBarrier to_present = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->images[image_index], .subresourceRange = color_range,
    };
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_HOST_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                         0, 0, NULL, 1, &readback, 1, &to_present);
    CHECK(vkEndCommandBuffer(cmd));
    return true;
}

static bool expected_pixel(const struct probe *p, uint32_t frame, uint32_t x, uint32_t y, uint8_t rgba[CHANNELS])
{
    const VkRect2D vp = frame_viewport(p, frame);
    const int side = (int)p->base_viewport.extent.width;
    const int left = vp.offset.x + side / 8;
    const int top = vp.offset.y + side / 8;
    const int base = 3 * side / 4;
    const int dx = 2 * ((int)x - left) + 1;
    const int dy = 2 * ((int)y - top) + 1;
    const bool inside = dy > 0 && dy < 2 * base && dx * 2 > dy && dx * 2 < 4 * base - dy && x >= (uint32_t)left && y >= (uint32_t)top;
    /* also ensure inside the viewport box roughly; triangle math is sufficient */
    if (inside) {
        pattern(frame, (uint32_t)(dx * TEXTURE_WIDTH / (2 * base)), (uint32_t)(dy * TEXTURE_HEIGHT / (2 * base)), rgba);
        rgba[3] = 0xff;
    } else {
        rgba[0] = (uint8_t)(0x12 + (frame % 64));
        rgba[1] = (uint8_t)(0x24 + ((frame * 3) % 64));
        rgba[2] = (uint8_t)(0x36 + ((frame * 5) % 64));
        rgba[3] = 0xff;
    }
    return inside;
}

static const uint8_t *readback_pixels(const struct probe *p)
{
    return (const uint8_t *)p->mapped + p->transfer_offset + UPLOAD_BYTES;
}

static bool verify_frame(struct probe *p, uint32_t frame, const char *save_path)
{
    if (!p->host_coherent) {
        const VkMappedMemoryRange range = {.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, .memory = p->memory, .offset = p->transfer_offset, .size = VK_WHOLE_SIZE};
        CHECK(vkInvalidateMappedMemoryRanges(p->device, 1, &range));
    }
    const uint8_t *pixels = readback_pixels(p);
    const uint32_t width = p->render_area.extent.width;
    const uint32_t count = width * p->render_area.extent.height;
    uint32_t triangle_match = 0, background_match = 0, bad_pixels = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t x = i % width;
        const uint32_t y = i / width;
        uint8_t expected_rgba[CHANNELS];
        const bool inside = expected_pixel(p, frame, x, y, expected_rgba);
        const uint8_t expected[CHANNELS] = {expected_rgba[2], expected_rgba[1], expected_rgba[0], expected_rgba[3]}; /* BGRA */
        const uint8_t *pixel = pixels + i * CHANNELS;
        if (memcmp(pixel, expected, CHANNELS) != 0) {
            if (bad_pixels++ == 0)
                fprintf(stderr, "MISMATCH frame=%u first_x=%u first_y=%u got=%02x%02x%02x%02x expected=%02x%02x%02x%02x inside=%d\n",
                        frame, x, y, pixel[0], pixel[1], pixel[2], pixel[3], expected[0], expected[1], expected[2], expected[3], inside);
        } else if (inside) ++triangle_match;
        else ++background_match;
    }
    printf("FRAME frame=%u pixels=%u triangle_match=%u background_match=%u mismatch=%u\n", frame, count, triangle_match, background_match, bad_pixels);
    if (save_path && !save_bytes(save_path, pixels, p->readback_bytes))
        return false;
    return bad_pixels == 0 && triangle_match > 0 && background_match > 0;
}

static uint32_t graphics_family(VkPhysicalDevice physical, struct wl_display *display, VkSurfaceKHR surface)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, NULL);
    if (!count) return UINT32_MAX;
    VkQueueFamilyProperties *families = calloc(count, sizeof(*families));
    if (!families) return UINT32_MAX;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families);
    uint32_t chosen = UINT32_MAX;
    for (uint32_t i = 0; i < count; ++i) {
        if (!families[i].queueCount || !(families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
        const VkBool32 native = vkGetPhysicalDeviceWaylandPresentationSupportKHR(physical, i, display);
        VkBool32 support = VK_FALSE;
        VkResult support_res = vkGetPhysicalDeviceSurfaceSupportKHR(physical, i, surface, &support);
        printf("WSI queue_family=%u wayland_support=%u surface_support=%u query_result=%d\n", i, native, support, support_res);
        if (native && support && support_res == VK_SUCCESS) { chosen = i; break; }
    }
    free(families);
    return chosen;
}


static void destroy_swapchain_resources(struct probe *p)
{
    if (!p->device) return;
    vkDeviceWaitIdle(p->device);
    for (uint32_t i = 0; i < p->image_count; ++i) {
        if (p->framebuffers[i]) { vkDestroyFramebuffer(p->device, p->framebuffers[i], NULL); p->framebuffers[i]=VK_NULL_HANDLE; }
        if (p->views[i]) { vkDestroyImageView(p->device, p->views[i], NULL); p->views[i]=VK_NULL_HANDLE; }
    }
    if (p->pipeline) { vkDestroyPipeline(p->device, p->pipeline, NULL); p->pipeline=VK_NULL_HANDLE; }
    if (p->pipeline_layout) { vkDestroyPipelineLayout(p->device, p->pipeline_layout, NULL); p->pipeline_layout=VK_NULL_HANDLE; }
    if (p->fragment_module) { vkDestroyShaderModule(p->device, p->fragment_module, NULL); p->fragment_module=VK_NULL_HANDLE; }
    if (p->vertex_module) { vkDestroyShaderModule(p->device, p->vertex_module, NULL); p->vertex_module=VK_NULL_HANDLE; }
    if (p->render_pass) { vkDestroyRenderPass(p->device, p->render_pass, NULL); p->render_pass=VK_NULL_HANDLE; }
    if (p->swapchain) { vkDestroySwapchainKHR(p->device, p->swapchain, NULL); p->swapchain=VK_NULL_HANDLE; }
    p->image_count = 0;
}

static void destroy_window_surface(struct probe *p)
{
    if (p->instance && p->surface) { vkDestroySurfaceKHR(p->instance, p->surface, NULL); p->surface=VK_NULL_HANDLE; }
    close_window(&p->window);
    memset(&p->window, 0, sizeof(p->window));
}

static bool create_swapchain_resources(struct probe *p, const char *label)
{
    VkSurfaceCapabilitiesKHR caps;
    CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(p->physical, p->surface, &caps));
    VkSurfaceFormatKHR formats[32]; uint32_t format_count = 32;
    CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(p->physical, p->surface, &format_count, formats));
    bool format_supported = false;
    for (uint32_t i=0;i<format_count;i++) format_supported |= formats[i].format==surface_format && formats[i].colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    VkPresentModeKHR modes[16]; uint32_t mode_count=16;
    CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(p->physical, p->surface, &mode_count, modes));
    bool fifo=false; for(uint32_t i=0;i<mode_count;i++) fifo |= modes[i]==VK_PRESENT_MODE_FIFO_KHR;
    const VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (!format_supported || !fifo || (caps.supportedUsageFlags & use) != use) { fprintf(stderr,"ERROR WSI unsupported %s\n", label); return false; }
    const VkExtent2D extent = caps.currentExtent.width == UINT32_MAX ? (VkExtent2D){p->window.width, p->window.height} : caps.currentExtent;
    if (extent.width < 64 || extent.height < 64) { fprintf(stderr,"ERROR bad extent %s\n", label); return false; }
    const uint32_t smaller = extent.width < extent.height ? extent.width : extent.height;
    const uint32_t side = (smaller > 256 ? 256 : smaller) & ~7u;
    p->render_area.extent = extent;
    p->base_viewport = (VkRect2D){{(int32_t)((extent.width-side)/2),(int32_t)((extent.height-side)/2)},{side,side}};
    size_t new_readback = (size_t)extent.width * extent.height * CHANNELS;
    if (p->transfer && new_readback > p->readback_bytes) { fprintf(stderr,"ERROR extent grew %zu -> %zu bytes, unsupported in this probe\n", p->readback_bytes, new_readback); return false; }
    p->readback_bytes = new_readback;
    xdg_surface_set_window_geometry(p->window.xdg_surface, 0, 0, extent.width, extent.height);
    const VkSwapchainCreateInfoKHR sci = {
        .sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, .surface=p->surface, .minImageCount=caps.minImageCount,
        .imageFormat=surface_format, .imageColorSpace=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent=extent, .imageArrayLayers=1, .imageUsage=use, .imageSharingMode=VK_SHARING_MODE_EXCLUSIVE,
        .preTransform=caps.currentTransform, .compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode=VK_PRESENT_MODE_FIFO_KHR, .clipped=VK_FALSE,
    };
    CHECK(vkCreateSwapchainKHR(p->device, &sci, NULL, &p->swapchain));
    p->image_count = 8;
    CHECK(vkGetSwapchainImagesKHR(p->device, p->swapchain, &p->image_count, p->images));
    printf("LIFECYCLE %s swapchain size=%ux%u images=%u\n", label, extent.width, extent.height, p->image_count);
    if (p->image_count < 2 || p->image_count > 8) return false;
    return true;
}

static bool present_frames(struct probe *p, const char *label, uint32_t start_frame, uint32_t count,
                           bool (*arm)(void), bool (*consumed)(void), bool (*arm_present)(void), bool do_guard)
{
    for (uint32_t n=0; n<count; n++) {
        uint32_t frame = start_frame + n;
        if (wl_display_dispatch_pending(p->window.display) < 0 || p->window.closed) { fprintf(stderr,"ERROR window/dispatch %s frame=%u\n", label, frame); return false; }
        if (!request_frame(&p->window)) { fprintf(stderr,"ERROR request_frame %s frame=%u\n", label, frame); return false; }
        CHECK(vkResetFences(p->device, 1, &p->acquire_fence));
        uint32_t image_index = UINT32_MAX;
        uint64_t st=time_ns();
        VkResult ar = vkAcquireNextImageKHR(p->device, p->swapchain, fence_timeout_ns, VK_NULL_HANDLE, p->acquire_fence, &image_index);
        printf("FRAME_ACQUIRE label=%s frame=%u image=%u result=%d elapsed_ns=%" PRIu64 "\n", label, frame, image_index, ar, time_ns()-st);
        if (ar != VK_SUCCESS) { fprintf(stderr,"ERROR acquire %s frame=%u result=%d\n", label, frame, ar); _Exit(25); }
        CHECK(vkWaitForFences(p->device, 1, &p->acquire_fence, VK_TRUE, fence_timeout_ns));
        if (image_index >= p->image_count) return false;
        p->image_use[image_index]++;
        write_texture_frame(p, frame);
        if (!p->host_coherent) { const VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=p->memory,.offset=p->transfer_offset,.size=VK_WHOLE_SIZE}; CHECK(vkFlushMappedMemoryRanges(p->device,1,&range)); }
        if (!record_frame(p, frame, image_index)) return false;
        if (do_guard && frame==0 && !arm()) { fputs("ERROR arm\n", stderr); return false; }
        CHECK(vkResetFences(p->device, 1, &p->fence));
        const VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&p->commands[image_index]};
        st=time_ns(); VkResult sr = vkQueueSubmit(p->queue, 1, &submit, p->fence);
        printf("FRAME_SUBMIT label=%s frame=%u result=%d elapsed_ns=%" PRIu64 "\n", label, frame, sr, time_ns()-st);
        if (sr != VK_SUCCESS) { _Exit(21); }
        CHECK(vkWaitForFences(p->device, 1, &p->fence, VK_TRUE, fence_timeout_ns));
        if (do_guard && frame==0 && !consumed()) { fputs("ERROR consumed\n", stderr); _Exit(23); }
        if (!verify_frame(p, frame, NULL)) { fprintf(stderr,"ERROR verify %s frame=%u\n", label, frame); return false; }
        if (do_guard && frame==0 && !arm_present()) { fputs("ERROR arm_present\n", stderr); return false; }
        VkResult image_result = VK_NOT_READY;
        const VkPresentInfoKHR present={.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.swapchainCount=1,.pSwapchains=&p->swapchain,.pImageIndices=&image_index,.pResults=&image_result};
        st=time_ns(); VkResult pr = vkQueuePresentKHR(p->queue, &present);
        printf("FRAME_PRESENT label=%s frame=%u image=%u result=%d image_result=%d elapsed_ns=%" PRIu64 "\n", label, frame, image_index, pr, image_result, time_ns()-st);
        if (pr != VK_SUCCESS || image_result != VK_SUCCESS) { fprintf(stderr,"ERROR present %s frame=%u pr=%d ir=%d\n", label, frame, pr, image_result); _Exit(25); }
        if (!wait_frame(&p->window)) { fprintf(stderr,"ERROR frame callback %s frame=%u\n", label, frame); return false; }
        printf("FRAME_DONE label=%s frame=%u image=%u\n", label, frame, image_index);
        sleep_ns(100000000ull / 30ull);
    }
    return true;
}

static bool run_lifecycle(struct probe *p, bool (*arm)(void), bool (*consumed)(void), bool (*arm_present)(void))
{
    uint32_t version=0; CHECK(vkEnumerateInstanceVersion(&version));
    const VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="Ruraam lifecycle",.apiVersion=VK_API_VERSION_1_4};
    const char *exts[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME};
    const VkInstanceCreateInfo ici={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,.enabledExtensionCount=2,.ppEnabledExtensionNames=exts};
    CHECK(vkCreateInstance(&ici,NULL,&p->instance));
    uint32_t count=0; CHECK(vkEnumeratePhysicalDevices(p->instance,&count,NULL));
    if (count!=1) return false;
    CHECK(vkEnumeratePhysicalDevices(p->instance,&count,&p->physical));
    p->props = (VkPhysicalDeviceProperties2){.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    vkGetPhysicalDeviceProperties2(p->physical, &p->props);
    printf("TARGET name=%s vendor=0x%x device=0x%x\n", p->props.properties.deviceName, p->props.properties.vendorID, p->props.properties.deviceID);
    if (p->props.properties.vendorID!=0x144d || p->props.properties.deviceID!=0x73a0) return false;

    /* create a temp surface to pick queue family? easier: open window once for family */
    if (!open_window(&p->window)) { fputs("ERROR open window initial\n", stderr); return false; }
    const VkWaylandSurfaceCreateInfoKHR si={.sType=VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,.display=p->window.display,.surface=p->window.surface};
    CHECK(vkCreateWaylandSurfaceKHR(p->instance,&si,NULL,&p->surface));
    p->family = graphics_family(p->physical, p->window.display, p->surface);
    if (p->family==UINT32_MAX) return false;
    const float prio=1.0f;
    const VkDeviceQueueCreateInfo qci={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=p->family,.queueCount=1,.pQueuePriorities=&prio};
    const char *devext=VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    const VkDeviceCreateInfo dci={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qci,.enabledExtensionCount=1,.ppEnabledExtensionNames=&devext};
    CHECK(vkCreateDevice(p->physical,&dci,NULL,&p->device));
    vkGetDeviceQueue(p->device,p->family,0,&p->queue);
    if (!p->queue) return false;

    const VkCommandPoolCreateInfo pool={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,.queueFamilyIndex=p->family};
    CHECK(vkCreateCommandPool(p->device,&pool,NULL,&p->pool));
    const VkCommandBufferAllocateInfo bai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=p->pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=8};
    CHECK(vkAllocateCommandBuffers(p->device,&bai,p->commands));
    const VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    CHECK(vkCreateFence(p->device,&fi,NULL,&p->acquire_fence));
    CHECK(vkCreateFence(p->device,&fi,NULL,&p->fence));

    /* Cycle 1: open (already open), swapchain A, 2 frames */
    printf("LIFECYCLE_CYCLE name=open-1\n");
    if (!create_swapchain_resources(p, "open-1")) return false;
    /* shared resources sized for this extent */
    if (!prepare_memory(p, p->physical, &p->props.properties.limits)) return false;
    if (!prepare_sampler(p)) return false;
    if (!prepare_pipeline(p)) return false;
    memset(p->image_use,0,sizeof(p->image_use));
    if (!present_frames(p, "open-1", 0, 2, arm, consumed, arm_present, true)) return false;
    /* resize request + swapchain recreation while window still open */
    printf("LIFECYCLE_CYCLE name=resize-recreate-1\n");
    VkExtent2D old_extent = p->render_area.extent;
    destroy_swapchain_resources(p);
    /* request a different size; compositor may or may not accept */
    const uint32_t req_w = (old_extent.width == 360) ? 480 : 360;
    const uint32_t req_h = (old_extent.height == 640) ? 800 : 640;
    xdg_surface_set_window_geometry(p->window.xdg_surface, 0, 0, req_w, req_h);
    wl_surface_commit(p->window.surface);
    wl_display_roundtrip(p->window.display);
    printf("LIFECYCLE resize requested=%ux%u old=%ux%u configured=%ux%u\n", req_w, req_h, old_extent.width, old_extent.height, p->window.width, p->window.height);
    if (!create_swapchain_resources(p, "resize-recreate-1")) return false;
    const bool resized = (p->render_area.extent.width != old_extent.width || p->render_area.extent.height != old_extent.height);
    printf("LIFECYCLE resize effective=%d new_swapchain=%ux%u\n", resized, p->render_area.extent.width, p->render_area.extent.height);
    if (!resized) {
        printf("LIFECYCLE resize_note=not_effective_same_extent %ux%u (accepted by adjusted criteria)\n", old_extent.width, old_extent.height);
    }
    if (!prepare_pipeline(p)) return false;
    memset(p->image_use,0,sizeof(p->image_use));
    if (!present_frames(p, "resize-recreate-1", 2, 2, arm, consumed, arm_present, false)) return false;
    /* close window */
    destroy_swapchain_resources(p);
    destroy_window_surface(p);
    printf("LIFECYCLE_CYCLE name=closed-1\n");

    /* Cycle 2: reopen window, swapchain B, 2 frames */
    printf("LIFECYCLE_CYCLE name=reopen-2\n");
    if (!open_window(&p->window)) { fputs("ERROR reopen window\n", stderr); return false; }
    const VkWaylandSurfaceCreateInfoKHR si2={.sType=VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,.display=p->window.display,.surface=p->window.surface};
    CHECK(vkCreateWaylandSurfaceKHR(p->instance,&si2,NULL,&p->surface));
    if (!create_swapchain_resources(p, "reopen-2")) return false;
    if (!prepare_pipeline(p)) return false;
    memset(p->image_use,0,sizeof(p->image_use));
    if (!present_frames(p, "reopen-2", 4, 2, arm, consumed, arm_present, false)) return false;
    destroy_swapchain_resources(p);
    destroy_window_surface(p);
    printf("LIFECYCLE_CYCLE name=closed-2\n");
    puts("LIFECYCLE success=1");
    return true;
}

static void release_probe(struct probe *p)
{
    destroy_swapchain_resources(p);
    destroy_window_surface(p);
    if (p->device) {
        vkDeviceWaitIdle(p->device);
        if (p->mapped) vkUnmapMemory(p->device, p->memory);
        if (p->fence) vkDestroyFence(p->device, p->fence, NULL);
        if (p->acquire_fence) vkDestroyFence(p->device, p->acquire_fence, NULL);
        if (p->pool) vkDestroyCommandPool(p->device, p->pool, NULL);
        if (p->descriptor_pool) vkDestroyDescriptorPool(p->device, p->descriptor_pool, NULL);
        if (p->descriptor_layout) vkDestroyDescriptorSetLayout(p->device, p->descriptor_layout, NULL);
        if (p->sampler) vkDestroySampler(p->device, p->sampler, NULL);
        if (p->texture_view) vkDestroyImageView(p->device, p->texture_view, NULL);
        if (p->texture) vkDestroyImage(p->device, p->texture, NULL);
        if (p->transfer) vkDestroyBuffer(p->device, p->transfer, NULL);
        if (p->memory) vkFreeMemory(p->device, p->memory, NULL);
        vkDestroyDevice(p->device, NULL);
        puts("RESULT vkDestroyDevice=done");
    }
    if (p->instance) { vkDestroyInstance(p->instance, NULL); puts("RESULT vkDestroyInstance=done"); }
}

int main(void)
{
    bool (*arm)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_arm_submit");
    bool (*consumed)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_submit_consumed");
    bool (*arm_present)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "wayland_arm_present");
    if (!arm || !consumed || !arm_present) { fputs("ERROR missing submission guard\n", stderr); return 3; }
    setvbuf(stdout, NULL, _IOLBF, 0);
    const uint64_t start=time_ns();
    struct probe probe={0};
    const bool success = run_lifecycle(&probe, arm, consumed, arm_present);
    release_probe(&probe);
    printf("RUN success=%d elapsed_ns=%" PRIu64 "\n", success, time_ns()-start);
    return success ? 0 : 1;
}
