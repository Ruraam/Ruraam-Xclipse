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
#include "shaders.inc"

enum {
    TEXTURE_WIDTH = 37, TEXTURE_HEIGHT = 35, SCALE = 4, CHANNELS = 4,
    WIDTH = TEXTURE_WIDTH * SCALE, HEIGHT = TEXTURE_HEIGHT * SCALE,
    UPLOAD_BYTES = TEXTURE_WIDTH * TEXTURE_HEIGHT * CHANNELS,
    READBACK_BYTES = WIDTH * HEIGHT * CHANNELS,
};
static const VkFormat color_format = VK_FORMAT_R8G8B8A8_UNORM;
static const VkRect2D render_area = {.extent = {WIDTH, HEIGHT}};
static const uint64_t fence_timeout_ns = 2000000000ull;
static const VkImageSubresourceRange color_range = {
    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1,
};

struct probe {
    VkInstance instance;
    VkDevice device;
    VkImage image;
    VkImageView view;
    VkImage texture;
    VkImageView texture_view;
    VkSampler sampler;
    VkDescriptorSetLayout descriptor_layout;
    VkDescriptorPool descriptor_pool;
    VkDescriptorSet descriptors;
    VkBuffer transfer;
    VkDeviceMemory memory;
    VkRenderPass render_pass;
    VkFramebuffer framebuffer;
    VkShaderModule vertex_module;
    VkShaderModule fragment_module;
    VkPipelineLayout pipeline_layout;
    VkPipeline pipeline;
    VkCommandPool pool;
    VkFence fence;
    void *mapped;
    bool host_coherent;
    VkDeviceSize transfer_offset;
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

static void pattern(uint32_t x, uint32_t y, uint8_t rgba[CHANNELS])
{
    rgba[0] = (uint8_t)(29 * x + 11 * y + 0x21);
    rgba[1] = (uint8_t)(7 * x + 43 * y + 0x6a);
    rgba[2] = (uint8_t)((17 * x) ^ (31 * y) ^ 0xa5);
    rgba[3] = (uint8_t)(0x80 + ((5 * x + 3 * y) & 0x7f));
}

static bool save_bytes(const char *path, const uint8_t *bytes, size_t count)
{
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        return false;
    }
    const size_t written = fwrite(bytes, 1, count, file);
    const int close_status = fclose(file);
    if (written != count || close_status != 0) {
        fprintf(stderr, "ERROR incomplete proof file %s\n", path);
        return false;
    }
    return true;
}

static bool create_image(VkDevice device, VkPhysicalDevice physical, uint32_t width, uint32_t height,
                         VkImageUsageFlags usage, VkImage *output)
{
    const VkImageCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D, .format = color_format, .extent = {width, height, 1},
        .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkImageFormatProperties format;
    CHECK(vkGetPhysicalDeviceImageFormatProperties(physical, info.format, info.imageType, info.tiling, usage, 0, &format));
    if (format.maxExtent.width < width || format.maxExtent.height < height ||
        !(format.sampleCounts & VK_SAMPLE_COUNT_1_BIT))
        return false;
    CHECK(vkCreateImage(device, &info, NULL, output));
    return true;
}

static VkMemoryRequirements image_requirements(VkDevice device, VkImage image, VkMemoryDedicatedRequirements *dedicated)
{
    const VkImageMemoryRequirementsInfo2 query = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2, .image = image,
    };
    VkMemoryRequirements2 requirements = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = dedicated};
    vkGetImageMemoryRequirements2(device, &query, &requirements);
    return requirements.memoryRequirements;
}

static bool prepare_memory(struct probe *p, VkPhysicalDevice physical, const VkPhysicalDeviceLimits *limits,
                           const char *texture_file)
{
    if (!create_image(p->device, physical, TEXTURE_WIDTH, TEXTURE_HEIGHT,
                      VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &p->texture) ||
        !create_image(p->device, physical, WIDTH, HEIGHT,
                      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &p->image))
        return false;

    const VkBufferCreateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = UPLOAD_BYTES + READBACK_BYTES,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    CHECK(vkCreateBuffer(p->device, &buffer, NULL, &p->transfer));

    const VkBufferMemoryRequirementsInfo2 buffer_query = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2, .buffer = p->transfer,
    };
    VkMemoryDedicatedRequirements texture_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryDedicatedRequirements image_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryDedicatedRequirements buffer_dedication = {.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 buffer_memory = {.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, .pNext = &buffer_dedication};
    const VkMemoryRequirements texture_req = image_requirements(p->device, p->texture, &texture_dedication);
    const VkMemoryRequirements image_req = image_requirements(p->device, p->image, &image_dedication);
    vkGetBufferMemoryRequirements2(p->device, &buffer_query, &buffer_memory);
    const VkMemoryRequirements buffer_req = buffer_memory.memoryRequirements;
    printf("REQUIREMENTS texture=%" PRIu64 " texture_alignment=%" PRIu64 " image=%" PRIu64
           " image_alignment=%" PRIu64 " buffer=%" PRIu64 " buffer_alignment=%" PRIu64
           " granularity=%" PRIu64 " atom_size=%" PRIu64 "\n", texture_req.size, texture_req.alignment,
           image_req.size, image_req.alignment, buffer_req.size, buffer_req.alignment,
           limits->bufferImageGranularity, limits->nonCoherentAtomSize);

    VkPhysicalDeviceMemoryProperties properties;
    vkGetPhysicalDeviceMemoryProperties(physical, &properties);
    const uint32_t compatible = texture_req.memoryTypeBits & image_req.memoryTypeBits & buffer_req.memoryTypeBits;
    const uint32_t type = find_host_memory(&properties, compatible);
    if (type == UINT32_MAX || texture_dedication.requiresDedicatedAllocation ||
        image_dedication.requiresDedicatedAllocation || buffer_dedication.requiresDedicatedAllocation) {
        fputs("ERROR shared host-visible allocation unavailable\n", stderr);
        return false;
    }
    const VkMemoryPropertyFlags flags = properties.memoryTypes[type].propertyFlags;
    p->host_coherent = (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    VkDeviceSize alignment = max_size(limits->bufferImageGranularity, buffer_req.alignment);
    if (!p->host_coherent)
        alignment = max_size(alignment, limits->nonCoherentAtomSize);

    const VkDeviceSize after_texture = align_up(texture_req.size, image_req.alignment);
    const VkDeviceSize after_image = align_up(image_req.size, texture_req.alignment);
    const VkDeviceSize texture_first_end = align_up(after_texture + image_req.size, alignment);
    const VkDeviceSize image_first_end = align_up(after_image + texture_req.size, alignment);
    const bool texture_first = texture_first_end <= image_first_end;
    const VkDeviceSize texture_offset = texture_first ? 0 : after_image;
    const VkDeviceSize image_offset = texture_first ? after_texture : 0;
    p->transfer_offset = texture_first ? texture_first_end : image_first_end;

    const VkMemoryAllocateInfo allocation = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = p->transfer_offset + buffer_req.size,
        .memoryTypeIndex = type,
    };
    printf("ALLOCATION count=1 requested_bytes=%" PRIu64 " texture_offset=%" PRIu64 " image_offset=%" PRIu64
           " transfer_offset=%" PRIu64 " type=%u heap=%u flags=0x%x\n",
           allocation.allocationSize, texture_offset, image_offset, p->transfer_offset, type,
           properties.memoryTypes[type].heapIndex, flags);
    CHECK(vkAllocateMemory(p->device, &allocation, NULL, &p->memory));
    CHECK(vkBindImageMemory(p->device, p->texture, p->memory, texture_offset));
    CHECK(vkBindImageMemory(p->device, p->image, p->memory, image_offset));
    CHECK(vkBindBufferMemory(p->device, p->transfer, p->memory, p->transfer_offset));
    CHECK(vkMapMemory(p->device, p->memory, 0, VK_WHOLE_SIZE, 0, &p->mapped));

    uint8_t *transfer = (uint8_t *)p->mapped + p->transfer_offset;
    for (uint32_t y = 0; y < TEXTURE_HEIGHT; ++y) {
        for (uint32_t x = 0; x < TEXTURE_WIDTH; ++x)
            pattern(x, y, transfer + (y * TEXTURE_WIDTH + x) * CHANNELS);
    }
    memset(transfer + UPLOAD_BYTES, 0xa5, READBACK_BYTES);
    if (!p->host_coherent) {
        const VkMappedMemoryRange transfer_range = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = p->memory, .offset = p->transfer_offset, .size = VK_WHOLE_SIZE,
        };
        CHECK(vkFlushMappedMemoryRanges(p->device, 1, &transfer_range));
    }
    return save_bytes(texture_file, transfer, UPLOAD_BYTES);
}

static bool prepare_sampler(struct probe *p)
{
    const VkImageViewCreateInfo view = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = p->texture,
        .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = color_format, .subresourceRange = color_range,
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

    const VkDescriptorSetLayoutBinding binding = {
        .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    const VkDescriptorSetLayoutCreateInfo layout = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &binding,
    };
    CHECK(vkCreateDescriptorSetLayout(p->device, &layout, NULL, &p->descriptor_layout));
    const VkDescriptorPoolSize slots = {.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1};
    const VkDescriptorPoolCreateInfo pool = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &slots,
    };
    CHECK(vkCreateDescriptorPool(p->device, &pool, NULL, &p->descriptor_pool));
    const VkDescriptorSetAllocateInfo desc = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = p->descriptor_pool,
        .descriptorSetCount = 1, .pSetLayouts = &p->descriptor_layout,
    };
    CHECK(vkAllocateDescriptorSets(p->device, &desc, &p->descriptors));
    const VkDescriptorImageInfo image = {
        .sampler = p->sampler, .imageView = p->texture_view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = p->descriptors, .dstBinding = 0,
        .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &image,
    };
    vkUpdateDescriptorSets(p->device, 1, &write, 0, NULL);
    return true;
}

static bool prepare_pipeline(struct probe *p)
{
    const VkImageViewCreateInfo view = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = p->image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = color_format,
        .subresourceRange = color_range,
    };
    CHECK(vkCreateImageView(p->device, &view, NULL, &p->view));

    const VkAttachmentDescription color = {
        .format = color_format, .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    };
    const VkAttachmentReference target = {.attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    const VkSubpassDescription subpass = {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &target,
    };
    const VkRenderPassCreateInfo render_pass = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &color,
        .subpassCount = 1, .pSubpasses = &subpass,
    };
    CHECK(vkCreateRenderPass(p->device, &render_pass, NULL, &p->render_pass));
    const VkFramebufferCreateInfo framebuffer = {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = p->render_pass,
        .attachmentCount = 1, .pAttachments = &p->view, .width = WIDTH, .height = HEIGHT, .layers = 1,
    };
    CHECK(vkCreateFramebuffer(p->device, &framebuffer, NULL, &p->framebuffer));

    const VkShaderModuleCreateInfo vertex = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(vertex_spirv), .pCode = vertex_spirv,
    };
    const VkShaderModuleCreateInfo fragment = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(fragment_spirv), .pCode = fragment_spirv,
    };
    CHECK(vkCreateShaderModule(p->device, &vertex, NULL, &p->vertex_module));
    CHECK(vkCreateShaderModule(p->device, &fragment, NULL, &p->fragment_module));
    const VkPipelineShaderStageCreateInfo shaders[] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT,
         .module = p->vertex_module, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
         .module = p->fragment_module, .pName = "main"},
    };

    const VkPipelineLayoutCreateInfo layout = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &p->descriptor_layout,
    };
    CHECK(vkCreatePipelineLayout(p->device, &layout, NULL, &p->pipeline_layout));
    const VkPipelineVertexInputStateCreateInfo vertices = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
    };
    const VkPipelineInputAssemblyStateCreateInfo assembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    };
    const VkViewport viewport = {.width = WIDTH, .height = HEIGHT, .maxDepth = 1.0f};
    const VkPipelineViewportStateCreateInfo viewport_state = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1, .pViewports = &viewport, .scissorCount = 1, .pScissors = &render_area,
    };
    const VkPipelineRasterizationStateCreateInfo rasterization = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1.0f,
    };
    const VkPipelineMultisampleStateCreateInfo samples = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    };
    const VkPipelineColorBlendAttachmentState color_write = {
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
    const VkPipelineColorBlendStateCreateInfo color_blend = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1, .pAttachments = &color_write,
    };
    const VkGraphicsPipelineCreateInfo pipeline = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = sizeof(shaders) / sizeof(shaders[0]), .pStages = shaders,
        .pVertexInputState = &vertices, .pInputAssemblyState = &assembly, .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization, .pMultisampleState = &samples, .pColorBlendState = &color_blend,
        .layout = p->pipeline_layout, .renderPass = p->render_pass, .subpass = 0, .basePipelineIndex = -1,
    };
    CHECK(vkCreateGraphicsPipelines(p->device, VK_NULL_HANDLE, 1, &pipeline, NULL, &p->pipeline));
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

    VkImageMemoryBarrier texture_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->texture, .subresourceRange = color_range,
    };
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &texture_barrier);
    const VkBufferImageCopy upload = {
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent = {TEXTURE_WIDTH, TEXTURE_HEIGHT, 1},
    };
    vkCmdCopyBufferToImage(*commands, p->transfer, p->texture, texture_barrier.newLayout, 1, &upload);
    texture_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    texture_barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    texture_barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    texture_barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, NULL, 0, NULL, 1, &texture_barrier);

    const VkClearValue background = {.color.float32 = {0, 0, 0, 0}};
    const VkRenderPassBeginInfo render_pass = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = p->render_pass,
        .framebuffer = p->framebuffer, .renderArea = render_area, .clearValueCount = 1, .pClearValues = &background,
    };
    vkCmdBeginRenderPass(*commands, &render_pass, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(*commands, VK_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline);
    vkCmdBindDescriptorSets(*commands, VK_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline_layout, 0, 1,
                            &p->descriptors, 0, NULL);
    vkCmdDraw(*commands, 3, 1, 0, 0);
    vkCmdEndRenderPass(*commands);

    const VkImageMemoryBarrier transition = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = p->image,
        .subresourceRange = color_range,
    };
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &transition);

    const VkBufferImageCopy copy = {
        .bufferOffset = UPLOAD_BYTES,
        .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent = {WIDTH, HEIGHT, 1},
    };
    vkCmdCopyImageToBuffer(*commands, p->image, transition.newLayout, p->transfer, 1, &copy);
    const VkBufferMemoryBarrier readback = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = p->transfer, .offset = UPLOAD_BYTES, .size = READBACK_BYTES,
    };
    vkCmdPipelineBarrier(*commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
                         0, 0, NULL, 1, &readback, 0, NULL);
    CHECK(vkEndCommandBuffer(*commands));
    printf("RECORD upload=%ux%u draws=1 vertices=3 sampler=nearest image=%ux%u format=R8G8B8A8_UNORM "
           "readback_bytes=%u elapsed_ns=%" PRIu64 "\n",
           TEXTURE_WIDTH, TEXTURE_HEIGHT, WIDTH, HEIGHT, READBACK_BYTES, time_ns() - start);
    return true;
}

static bool verify_pixels(struct probe *p, const char *output)
{
    const uint64_t start = time_ns();
    if (!p->host_coherent) {
        const VkMappedMemoryRange readback = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .memory = p->memory, .offset = p->transfer_offset, .size = VK_WHOLE_SIZE,
        };
        CHECK(vkInvalidateMappedMemoryRanges(p->device, 1, &readback));
    }
    const uint8_t *pixels = (const uint8_t *)p->mapped + p->transfer_offset + UPLOAD_BYTES;
    uint32_t bad_pixels = 0;
    for (uint32_t i = 0; i < WIDTH * HEIGHT; ++i) {
        const uint32_t x = i % WIDTH;
        const uint32_t y = i / WIDTH;
        uint8_t expected[CHANNELS];
        pattern(x / SCALE, y / SCALE, expected);
        const uint8_t *pixel = pixels + i * CHANNELS;
        if (memcmp(pixel, expected, CHANNELS) != 0) {
            if (bad_pixels++ == 0)
                fprintf(stderr, "MISMATCH first_x=%u first_y=%u got=%02x%02x%02x%02x expected=%02x%02x%02x%02x\n",
                        x, y, pixel[0], pixel[1], pixel[2], pixel[3], expected[0], expected[1], expected[2], expected[3]);
        }
    }
    printf("VERIFY pixels=%u match=%u mismatch=%u bytes=%u elapsed_ns=%" PRIu64 "\n",
           WIDTH * HEIGHT, WIDTH * HEIGHT - bad_pixels, bad_pixels, READBACK_BYTES, time_ns() - start);
    return save_bytes(output, pixels, READBACK_BYTES) && bad_pixels == 0;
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

static bool run_probe(struct probe *p, const char *pixels_file, const char *texture_file,
                      bool (*arm)(void), bool (*consumed)(void))
{
    uint32_t version = 0;
    CHECK(vkEnumerateInstanceVersion(&version));
    if (version < VK_API_VERSION_1_4)
        return false;
    const VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Ruraam Xclipse offscreen texture sampling",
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
    if (!queue || !prepare_memory(p, physical, &properties.properties.limits, texture_file) ||
        !prepare_sampler(p) || !prepare_pipeline(p))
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
        vkDestroyPipeline(p->device, p->pipeline, NULL);
        vkDestroyPipelineLayout(p->device, p->pipeline_layout, NULL);
        vkDestroyShaderModule(p->device, p->fragment_module, NULL);
        vkDestroyShaderModule(p->device, p->vertex_module, NULL);
        vkDestroyFramebuffer(p->device, p->framebuffer, NULL);
        vkDestroyRenderPass(p->device, p->render_pass, NULL);
        vkDestroyImageView(p->device, p->view, NULL);
        vkDestroyDescriptorPool(p->device, p->descriptor_pool, NULL);
        vkDestroyDescriptorSetLayout(p->device, p->descriptor_layout, NULL);
        vkDestroySampler(p->device, p->sampler, NULL);
        vkDestroyImageView(p->device, p->texture_view, NULL);
        vkDestroyImage(p->device, p->texture, NULL);
        vkDestroyBuffer(p->device, p->transfer, NULL);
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
    if (argc != 2 && argc != 3)
        return 2;
    bool (*arm)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_arm_submit");
    bool (*consumed)(void) = (bool (*)(void))dlsym(RTLD_DEFAULT, "offscreen_submit_consumed");
    if (!arm || !consumed) {
        fputs("ERROR missing submission guard\n", stderr);
        return 3;
    }
    if (argc == 2 && strcmp(argv[1], "--guard-check") == 0) {
        /* This FD cannot reach a device even if the guard is absent. */
        ioctl(-1, DRM_IOCTL_AMDGPU_CS, NULL);
        return 4;
    }
    if (argc != 3)
        return 2;

    setvbuf(stdout, NULL, _IOLBF, 0);
    const uint64_t start = time_ns();
    struct probe probe = {0};
    const bool success = run_probe(&probe, argv[1], argv[2], arm, consumed);
    release_probe(&probe);
    printf("RUN success=%d elapsed_ns=%" PRIu64 "\n", success, time_ns() - start);
    return success ? 0 : 1;
}
