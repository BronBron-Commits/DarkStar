#include "VulkanHelpers.h"
#include <stdexcept>

uint32_t VulkanHelpers::findMemoryType(
    uint32_t typeFilter, 
    VkMemoryPropertyFlags properties, 
    VkPhysicalDevice physicalDevice
) {
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && 
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("Failed to find suitable Vulkan memory type!");
}
