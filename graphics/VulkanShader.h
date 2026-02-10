#pragma once
#include <vulkan/vulkan.h>
#include <string>

class VulkanShader {
public:
    void load(const std::string& path, VkDevice device);
    void destroy(VkDevice device);
    VkShaderModule getModule() const;
private:
    VkShaderModule shaderModule = VK_NULL_HANDLE;
};
