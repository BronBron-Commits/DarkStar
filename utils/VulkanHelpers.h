#pragma once
#include <vulkan/vulkan.h>

namespace VulkanHelpers {
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties, VkPhysicalDevice physicalDevice);
}
