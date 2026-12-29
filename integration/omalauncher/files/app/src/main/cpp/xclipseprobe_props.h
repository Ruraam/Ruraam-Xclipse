#ifndef RURAAM_XCLIPSE_PROBE_PROPS_H
#define RURAAM_XCLIPSE_PROBE_PROPS_H
#include <stdlib.h>
#include <vulkan/vulkan.h>
/* Keep allocation tied to the complete Vulkan ABI structure. */
static inline VkPhysicalDeviceProperties *xclipseprobe_alloc_properties(void) {
    return (VkPhysicalDeviceProperties *)calloc(1, sizeof(VkPhysicalDeviceProperties));
}
#endif
