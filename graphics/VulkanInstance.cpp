#include "VulkanInstance.h"
#include "vr_runtime/OpenXRManager.h"
#include "utils/Logging.h"
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

void VulkanInstance::initialize(const std::vector<const char*>& extensions, uint32_t apiVersion, OpenXRManager* xrManager) {
	uint32_t extensionCount = 0;
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
	std::vector<VkExtensionProperties> availableExtensions(extensionCount);
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, availableExtensions.data());

	std::unordered_set<std::string> available;
	available.reserve(availableExtensions.size());
	for (const auto& ext : availableExtensions) {
		available.insert(ext.extensionName);
	}

	for (const char* ext : extensions) {
		if (!ext || ext[0] == '\0') {
			continue;
		}
		if (available.find(ext) == available.end()) {
			throw std::runtime_error(std::string("Missing Vulkan instance extension: ") + ext);
		}
	}

	VkApplicationInfo appInfo{};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "DarkStar";
	appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.pEngineName = "DarkStar";
	appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.apiVersion = apiVersion;

	VkInstanceCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
	createInfo.ppEnabledExtensionNames = extensions.data();
	createInfo.enabledLayerCount = 0;

	if (xrManager && xrManager->supportsVulkanEnable2()) {
		instance = xrManager->createVulkanInstance(createInfo);
	} else {
		VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
		if (result != VK_SUCCESS) {
			throw std::runtime_error("Failed to create Vulkan instance. VkResult=" + std::to_string(result));
		}
	}
}

void VulkanInstance::shutdown() {
	if (instance != VK_NULL_HANDLE) {
		vkDestroyInstance(instance, nullptr);
		instance = VK_NULL_HANDLE;
	}
}
VkInstance VulkanInstance::getInstance() const { return instance; }
