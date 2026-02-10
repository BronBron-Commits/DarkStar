#pragma once
#include <Windows.h>
#include <vulkan/vulkan.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <string>
#include <vector>
#include "VREyeConfig.h"

class OpenXRManager {
public:
    void initialize();
    void initializeSession(VkInstance instance,
                           VkPhysicalDevice physicalDevice,
                           VkDevice device,
                           uint32_t queueFamilyIndex,
                           VkQueue queue);
    void createSwapchains();
    void shutdown();
    void pollEvents();
    bool isSessionRunning() const;
    bool shouldExit() const;
    bool beginFrame();
    void endFrame();
    bool shouldRenderFrame() const;
    size_t getViewCount() const;
    VkFormat getSwapchainFormat(size_t viewIndex) const;
    VkExtent2D getSwapchainExtent(size_t viewIndex) const;
    size_t getSwapchainImageCount(size_t viewIndex) const;
    VkImage getSwapchainImage(size_t viewIndex, uint32_t imageIndex) const;
    uint32_t getCurrentImageIndex(size_t viewIndex) const;
    std::vector<VREyeConfig> getViewProjectionMatrices() const;
    const std::vector<const char*>& getRequiredInstanceExtensions() const;
    const std::vector<const char*>& getRequiredDeviceExtensions() const;
    uint32_t getMinVulkanApiVersion() const;
    VkPhysicalDevice getVulkanPhysicalDevice(VkInstance vkInstance) const;
    bool supportsVulkanEnable2() const;
    VkInstance createVulkanInstance(const VkInstanceCreateInfo& createInfo) const;
    VkDevice createVulkanDevice(VkPhysicalDevice physicalDevice, const VkDeviceCreateInfo& createInfo) const;
private:
    void loadExtensionFunctions();
    void destroySwapchains();
    int64_t selectSwapchainFormat(const std::vector<int64_t>& formats) const;
    XrInstance instance = XR_NULL_HANDLE;
    XrSystemId systemId = XR_NULL_SYSTEM_ID;
    XrSession session = XR_NULL_HANDLE;
    XrSpace appSpace = XR_NULL_HANDLE;
    XrSessionState sessionState = XR_SESSION_STATE_UNKNOWN;
    bool sessionRunning = false;
    bool exitRequested = false;
    bool frameBegun = false;
    bool shouldRender = false;
    bool useVulkanEnable2 = false;
    uint32_t minVulkanApiVersion = VK_API_VERSION_1_0;
    std::vector<XrViewConfigurationView> viewConfigViews;
    std::vector<std::string> instanceExtensionStorage;
    std::vector<std::string> deviceExtensionStorage;
    std::vector<const char*> instanceExtensions;
    std::vector<const char*> deviceExtensions;
    struct SwapchainView {
        XrSwapchain handle = XR_NULL_HANDLE;
        int32_t width = 0;
        int32_t height = 0;
        int64_t format = 0;
        std::vector<XrSwapchainImageVulkanKHR> images;
    };
    std::vector<SwapchainView> swapchains;
    std::vector<uint32_t> currentImageIndices;
    std::vector<XrView> views;
    std::vector<XrCompositionLayerProjectionView> projectionViews;
    XrFrameState frameState{XR_TYPE_FRAME_STATE};
    PFN_xrGetVulkanInstanceExtensionsKHR xrGetVulkanInstanceExtensionsKHR = nullptr;
    PFN_xrGetVulkanDeviceExtensionsKHR xrGetVulkanDeviceExtensionsKHR = nullptr;
    PFN_xrGetVulkanGraphicsDeviceKHR xrGetVulkanGraphicsDeviceKHR = nullptr;
    PFN_xrGetVulkanGraphicsRequirementsKHR xrGetVulkanGraphicsRequirementsKHR = nullptr;
    PFN_xrGetVulkanGraphicsDevice2KHR xrGetVulkanGraphicsDevice2KHR = nullptr;
    PFN_xrGetVulkanGraphicsRequirements2KHR xrGetVulkanGraphicsRequirements2KHR = nullptr;
    PFN_xrCreateVulkanInstanceKHR xrCreateVulkanInstanceKHR = nullptr;
    PFN_xrCreateVulkanDeviceKHR xrCreateVulkanDeviceKHR = nullptr;
};
