#pragma once
#include <vulkan/vulkan.h>
#include <vector>

class OpenXRManager;

class VulkanInstance {
public:
    void initialize(const std::vector<const char*>& extensions, uint32_t apiVersion, OpenXRManager* xrManager);
    void shutdown();
    VkInstance getInstance() const;
private:
    VkInstance instance = VK_NULL_HANDLE;
};
