#pragma once
#include "VulkanPipeline.h"
#include "VulkanBuffers.h"
#include "VulkanShader.h"
#include "VulkanInstance.h"
#include "VulkanSwapchain.h"
#include <array>
#include <vector>

struct GLFWwindow;
class OpenXRManager;

class VulkanRenderer {
public:
    static constexpr int kMaxFramesInFlight = 2;
    void initialize(GLFWwindow* windowHandle,
                    const std::vector<const char*>& requiredInstanceExtensions,
                    const std::vector<const char*>& requiredDeviceExtensions,
                    uint32_t apiVersion,
                    OpenXRManager* xrManager);
    void initializeOpenXRTargets(OpenXRManager& xrManager);
    void shutdown();
    void renderFrame(OpenXRManager& xrManager);
    VkInstance getInstance() const;
    VkPhysicalDevice getPhysicalDevice() const;
    VkDevice getDevice() const;
    uint32_t getGraphicsFamily() const;
    VkQueue getGraphicsQueue() const;
private:
    GLFWwindow* window = nullptr;
    bool desktopSwapchainEnabled = false;
    bool xrSwapchainEnabled = false;
    VulkanInstance instance;
    VulkanSwapchain swapchain;
    VulkanPipeline pipeline;
    struct XrSwapchainTarget {
        VkFormat format = VK_FORMAT_UNDEFINED;
        VkExtent2D extent{};
        VkRenderPass renderPass = VK_NULL_HANDLE;
        VulkanPipeline pipeline;
        std::vector<VkImageView> imageViews;
        std::vector<VkFramebuffer> framebuffers;
        std::vector<VkCommandBuffer> commandBuffers;
    };
    std::vector<XrSwapchainTarget> xrTargets;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    uint32_t graphicsFamily = 0;
    uint32_t presentFamily = 0;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers;
    std::array<VkSemaphore, kMaxFramesInFlight> imageAvailableSemaphores{};
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::array<VkFence, kMaxFramesInFlight> inFlightFences{};
    std::vector<VkFence> imagesInFlight;
    size_t currentFrame = 0;
};
