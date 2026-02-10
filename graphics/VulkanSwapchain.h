#pragma once
#include <vulkan/vulkan.h>
#include <vector>

struct GLFWwindow;

class VulkanSwapchain {
public:
    void create(VkPhysicalDevice physicalDevice,
                VkDevice device,
                VkSurfaceKHR surface,
                GLFWwindow* window,
                uint32_t graphicsFamily,
                uint32_t presentFamily);
    void destroy();
    VkSwapchainKHR getSwapchain() const;
    VkFormat getFormat() const;
    VkExtent2D getExtent() const;
    const std::vector<VkImageView>& getImageViews() const;
private:
    VkDevice device = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    std::vector<VkImage> images;
    std::vector<VkImageView> imageViews;
};
