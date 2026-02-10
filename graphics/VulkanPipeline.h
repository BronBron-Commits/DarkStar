#pragma once
#include <vulkan/vulkan.h>
#include <string>

class VulkanPipeline {
public:
    void create(VkDevice device,
                VkRenderPass renderPass,
                VkExtent2D extent,
                const std::string& vertPath,
                const std::string& fragPath);
    void destroy(VkDevice device);
    VkPipeline getPipeline() const;
    VkPipelineLayout getLayout() const;
private:
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
};
