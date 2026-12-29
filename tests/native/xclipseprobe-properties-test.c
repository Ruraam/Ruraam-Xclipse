#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>
#include "xclipseprobe_props.h"
static void mock_vkGetPhysicalDeviceProperties(VkPhysicalDeviceProperties *properties) {
    memset(properties, 0x5a, sizeof(*properties));
    properties->apiVersion = VK_API_VERSION_1_0;
    properties->vendorID = 0x1002;
    properties->deviceID = 0x73ff;
    properties->deviceName[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE - 1] = '\0';
}
int main(void) {
    VkPhysicalDeviceProperties *properties = xclipseprobe_alloc_properties();
    if (properties == NULL) return 1;
    if (sizeof(*properties) <= 292) return 2;
    mock_vkGetPhysicalDeviceProperties(properties);
    if (properties->vendorID != 0x1002 || properties->deviceID != 0x73ff) return 3;
    if (((const unsigned char *)properties)[sizeof(*properties) - 1] != 0x5a) return 4;
    free(properties);
    puts("xclipseprobe-properties: PASS (full VkPhysicalDeviceProperties allocation)");
    return 0;
}
