#include "OpenXRManager.h"
#include "utils/Logging.h"
#include <cstring>
#include <sstream>
#include <stdexcept>

namespace {
void checkXr(XrResult result, const char* message) {
	if (XR_FAILED(result)) {
		throw std::runtime_error(message);
	}
}
}

void OpenXRManager::initialize() {
	uint32_t extCount = 0;
	xrEnumerateInstanceExtensionProperties(nullptr, 0, &extCount, nullptr);
	std::vector<XrExtensionProperties> availableExts(extCount, {XR_TYPE_EXTENSION_PROPERTIES});
	xrEnumerateInstanceExtensionProperties(nullptr, extCount, &extCount, availableExts.data());

	bool hasEnable2 = false;
	bool hasEnable1 = false;
	Logging::log("OpenXR instance extensions:");
	for (const auto& ext : availableExts) {
		Logging::log(std::string("  ") + ext.extensionName);
		if (std::strcmp(ext.extensionName, XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME) == 0) {
			hasEnable2 = true;
		}
		if (std::strcmp(ext.extensionName, XR_KHR_VULKAN_ENABLE_EXTENSION_NAME) == 0) {
			hasEnable1 = true;
		}
	}

	if (!hasEnable2 && !hasEnable1) {
		throw std::runtime_error("OpenXR runtime does not support Vulkan enable extensions.");
	}

	useVulkanEnable2 = hasEnable2;

	XrInstanceCreateInfo createInfo{XR_TYPE_INSTANCE_CREATE_INFO};
	std::strncpy(createInfo.applicationInfo.applicationName, "DarkStar", XR_MAX_APPLICATION_NAME_SIZE - 1);
	createInfo.applicationInfo.applicationVersion = 1;
	std::strncpy(createInfo.applicationInfo.engineName, "DarkStar", XR_MAX_ENGINE_NAME_SIZE - 1);
	createInfo.applicationInfo.engineVersion = 1;
	createInfo.applicationInfo.apiVersion = XR_CURRENT_API_VERSION;

	std::vector<const char*> requiredExtensions;
	if (hasEnable1) {
		requiredExtensions.push_back(XR_KHR_VULKAN_ENABLE_EXTENSION_NAME);
	}
	if (hasEnable2) {
		requiredExtensions.push_back(XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME);
	}
	createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
	createInfo.enabledExtensionNames = requiredExtensions.data();

	checkXr(xrCreateInstance(&createInfo, &instance), "Failed to create OpenXR instance.");

	loadExtensionFunctions();

	XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
	systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
	XrResult systemResult = xrGetSystem(instance, &systemInfo, &systemId);
	if (systemResult == XR_ERROR_FORM_FACTOR_UNAVAILABLE) {
		systemInfo.formFactor = XR_FORM_FACTOR_HANDHELD_DISPLAY;
		systemResult = xrGetSystem(instance, &systemInfo, &systemId);
	}
	if (XR_FAILED(systemResult)) {
		throw std::runtime_error("Failed to get OpenXR system. XrResult=" + std::to_string(systemResult));
	}

		XrGraphicsRequirementsVulkanKHR graphicsRequirements{XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN_KHR};
		if (useVulkanEnable2 && xrGetVulkanGraphicsRequirements2KHR) {
			checkXr(xrGetVulkanGraphicsRequirements2KHR(instance, systemId, &graphicsRequirements),
					"Failed to get Vulkan graphics requirements (enable2).");
		} else {
			checkXr(xrGetVulkanGraphicsRequirementsKHR(instance, systemId, &graphicsRequirements),
					"Failed to get Vulkan graphics requirements.");
		}
		minVulkanApiVersion = graphicsRequirements.minApiVersionSupported;
		if (minVulkanApiVersion == 0) {
			minVulkanApiVersion = VK_API_VERSION_1_0;
		}
		Logging::log("OpenXR Vulkan API min: " + std::to_string(minVulkanApiVersion) +
					 ", max: " + std::to_string(graphicsRequirements.maxApiVersionSupported));

	uint32_t viewCount = 0;
	checkXr(xrEnumerateViewConfigurationViews(instance,
											  systemId,
											  XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
											  0,
											  &viewCount,
											  nullptr),
			"Failed to enumerate view config views.");
	viewConfigViews.resize(viewCount, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
	checkXr(xrEnumerateViewConfigurationViews(instance,
											  systemId,
											  XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
											  viewCount,
											  &viewCount,
											  viewConfigViews.data()),
			"Failed to enumerate view config views.");

	instanceExtensions.clear();
	instanceExtensionStorage.clear();
	deviceExtensions.clear();
	deviceExtensionStorage.clear();

	if (xrGetVulkanInstanceExtensionsKHR && xrGetVulkanDeviceExtensionsKHR) {
		uint32_t extensionSize = 0;
		checkXr(xrGetVulkanInstanceExtensionsKHR(instance, systemId, 0, &extensionSize, nullptr),
				"Failed to get Vulkan instance extension size.");
		std::vector<char> instanceExtBuffer(extensionSize);
		checkXr(xrGetVulkanInstanceExtensionsKHR(instance, systemId, extensionSize, &extensionSize, instanceExtBuffer.data()),
				"Failed to get Vulkan instance extensions.");
		if (extensionSize > 0) {
			instanceExtBuffer[extensionSize - 1] = '\0';
		}
		std::string instanceExts(instanceExtBuffer.data());
		{
			std::istringstream stream(instanceExts);
			std::string item;
			while (stream >> item) {
				if (item.empty()) {
					continue;
				}
				if (item.rfind("VK_", 0) != 0) {
					continue;
				}
				bool valid = true;
				for (char c : item) {
					if (!(c == '_' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) {
						valid = false;
						break;
					}
				}
				if (!valid) {
					continue;
				}
				instanceExtensionStorage.push_back(item);
				instanceExtensions.push_back(instanceExtensionStorage.back().c_str());
			}
		}

		extensionSize = 0;
		checkXr(xrGetVulkanDeviceExtensionsKHR(instance, systemId, 0, &extensionSize, nullptr),
				"Failed to get Vulkan device extension size.");
		std::vector<char> deviceExtBuffer(extensionSize);
		checkXr(xrGetVulkanDeviceExtensionsKHR(instance, systemId, extensionSize, &extensionSize, deviceExtBuffer.data()),
				"Failed to get Vulkan device extensions.");
		if (extensionSize > 0) {
			deviceExtBuffer[extensionSize - 1] = '\0';
		}
		std::string deviceExts(deviceExtBuffer.data());
		{
			std::istringstream stream(deviceExts);
			std::string item;
			while (stream >> item) {
				if (item.empty()) {
					continue;
				}
				if (item.rfind("VK_", 0) != 0) {
					continue;
				}
				bool valid = true;
				for (char c : item) {
					if (!(c == '_' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) {
						valid = false;
						break;
					}
				}
				if (!valid) {
					continue;
				}
				deviceExtensionStorage.push_back(item);
				deviceExtensions.push_back(deviceExtensionStorage.back().c_str());
			}
		}
	}

	if (!instanceExtensions.empty()) {
		Logging::log("OpenXR Vulkan instance extensions:");
		for (const char* ext : instanceExtensions) {
			Logging::log(std::string("  ") + ext);
		}
	} else {
		Logging::log("OpenXR returned no Vulkan instance extensions; proceeding without additional instance extensions.");
	}

	Logging::log("OpenXR instance created.");
}

void OpenXRManager::initializeSession(VkInstance vkInstance,
									  VkPhysicalDevice physicalDevice,
									  VkDevice device,
									  uint32_t queueFamilyIndex,
									  VkQueue queue) {
	(void)queue;
	XrGraphicsBindingVulkanKHR graphicsBinding{XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR};
	graphicsBinding.instance = vkInstance;
	graphicsBinding.physicalDevice = physicalDevice;
	graphicsBinding.device = device;
	graphicsBinding.queueFamilyIndex = queueFamilyIndex;
	graphicsBinding.queueIndex = 0;

	XrSessionCreateInfo sessionInfo{XR_TYPE_SESSION_CREATE_INFO};
	sessionInfo.next = &graphicsBinding;
	sessionInfo.systemId = systemId;
	XrResult sessionResult = xrCreateSession(instance, &sessionInfo, &session);
	if (XR_FAILED(sessionResult)) {
		throw std::runtime_error("Failed to create OpenXR session. XrResult=" + std::to_string(sessionResult));
	}

	XrReferenceSpaceCreateInfo spaceInfo{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
	spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
	spaceInfo.poseInReferenceSpace.orientation.w = 1.0f;
	checkXr(xrCreateReferenceSpace(session, &spaceInfo, &appSpace), "Failed to create reference space.");

	Logging::log("OpenXR session created.");
}

int64_t OpenXRManager::selectSwapchainFormat(const std::vector<int64_t>& formats) const {
	const int64_t preferred = static_cast<int64_t>(VK_FORMAT_B8G8R8A8_SRGB);
	for (int64_t format : formats) {
		if (format == preferred) {
			return format;
		}
	}
	return formats.empty() ? static_cast<int64_t>(VK_FORMAT_B8G8R8A8_UNORM) : formats[0];
}

void OpenXRManager::createSwapchains() {
	if (session == XR_NULL_HANDLE) {
		throw std::runtime_error("OpenXR session is not initialized.");
	}

	uint32_t formatCount = 0;
	checkXr(xrEnumerateSwapchainFormats(session, 0, &formatCount, nullptr),
			"Failed to enumerate swapchain formats.");
	std::vector<int64_t> formats(formatCount);
	checkXr(xrEnumerateSwapchainFormats(session, formatCount, &formatCount, formats.data()),
			"Failed to get swapchain formats.");

	int64_t chosenFormat = selectSwapchainFormat(formats);

	swapchains.clear();
	swapchains.resize(viewConfigViews.size());
	currentImageIndices.assign(viewConfigViews.size(), 0);

	for (size_t i = 0; i < viewConfigViews.size(); ++i) {
		const auto& viewConfig = viewConfigViews[i];
		SwapchainView& swapchain = swapchains[i];
		swapchain.width = static_cast<int32_t>(viewConfig.recommendedImageRectWidth);
		swapchain.height = static_cast<int32_t>(viewConfig.recommendedImageRectHeight);
		swapchain.format = chosenFormat;

		XrSwapchainCreateInfo createInfo{XR_TYPE_SWAPCHAIN_CREATE_INFO};
		createInfo.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
		createInfo.format = swapchain.format;
		createInfo.sampleCount = viewConfig.recommendedSwapchainSampleCount;
		createInfo.width = static_cast<uint32_t>(swapchain.width);
		createInfo.height = static_cast<uint32_t>(swapchain.height);
		createInfo.faceCount = 1;
		createInfo.arraySize = 1;
		createInfo.mipCount = 1;

		checkXr(xrCreateSwapchain(session, &createInfo, &swapchain.handle),
				"Failed to create OpenXR swapchain.");

		uint32_t imageCount = 0;
		checkXr(xrEnumerateSwapchainImages(swapchain.handle, 0, &imageCount, nullptr),
				"Failed to enumerate swapchain images.");
		swapchain.images.resize(imageCount, {XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR});
		checkXr(xrEnumerateSwapchainImages(swapchain.handle,
									imageCount,
									&imageCount,
									reinterpret_cast<XrSwapchainImageBaseHeader*>(swapchain.images.data())),
				"Failed to get swapchain images.");
	}
}

void OpenXRManager::shutdown() {
	destroySwapchains();
	if (appSpace != XR_NULL_HANDLE) {
		xrDestroySpace(appSpace);
		appSpace = XR_NULL_HANDLE;
	}
	if (session != XR_NULL_HANDLE) {
		xrDestroySession(session);
		session = XR_NULL_HANDLE;
	}
	if (instance != XR_NULL_HANDLE) {
		xrDestroyInstance(instance);
		instance = XR_NULL_HANDLE;
	}
}

void OpenXRManager::pollEvents() {
	XrEventDataBuffer eventData{XR_TYPE_EVENT_DATA_BUFFER};
	while (xrPollEvent(instance, &eventData) == XR_SUCCESS) {
		if (eventData.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
			auto stateChanged = *reinterpret_cast<XrEventDataSessionStateChanged*>(&eventData);
			sessionState = stateChanged.state;
			if (sessionState == XR_SESSION_STATE_READY) {
				XrSessionBeginInfo beginInfo{XR_TYPE_SESSION_BEGIN_INFO};
				beginInfo.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
				checkXr(xrBeginSession(session, &beginInfo), "Failed to begin OpenXR session.");
				sessionRunning = true;
			} else if (sessionState == XR_SESSION_STATE_STOPPING) {
				xrEndSession(session);
				sessionRunning = false;
			} else if (sessionState == XR_SESSION_STATE_EXITING || sessionState == XR_SESSION_STATE_LOSS_PENDING) {
				sessionRunning = false;
				exitRequested = true;
			}
		}
		eventData = {XR_TYPE_EVENT_DATA_BUFFER};
	}
}

bool OpenXRManager::isSessionRunning() const {
	return sessionRunning;
}

bool OpenXRManager::shouldExit() const {
	return exitRequested;
}

bool OpenXRManager::beginFrame() {
	if (!sessionRunning || session == XR_NULL_HANDLE) {
		return false;
	}
	if (swapchains.empty()) {
		throw std::runtime_error("OpenXR swapchains are not created.");
	}

	XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
	frameState = {XR_TYPE_FRAME_STATE};
	checkXr(xrWaitFrame(session, &waitInfo, &frameState), "Failed to wait for OpenXR frame.");

	XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
	checkXr(xrBeginFrame(session, &beginInfo), "Failed to begin OpenXR frame.");
	frameBegun = true;
	shouldRender = frameState.shouldRender == XR_TRUE;

	if (!shouldRender) {
		return true;
	}

	views.resize(viewConfigViews.size(), {XR_TYPE_VIEW});
	XrViewState viewState{XR_TYPE_VIEW_STATE};
	uint32_t viewCount = 0;
	XrViewLocateInfo locateInfo{XR_TYPE_VIEW_LOCATE_INFO};
	locateInfo.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
	locateInfo.displayTime = frameState.predictedDisplayTime;
	locateInfo.space = appSpace;
	checkXr(xrLocateViews(session, &locateInfo, &viewState, static_cast<uint32_t>(views.size()), &viewCount, views.data()),
			"Failed to locate OpenXR views.");

	projectionViews.resize(viewCount, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW});
	for (uint32_t i = 0; i < viewCount; ++i) {
		SwapchainView& swapchain = swapchains[i];
		XrSwapchainImageAcquireInfo acquireInfo{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
		checkXr(xrAcquireSwapchainImage(swapchain.handle, &acquireInfo, &currentImageIndices[i]),
				"Failed to acquire OpenXR swapchain image.");
		XrSwapchainImageWaitInfo waitInfoImg{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
		waitInfoImg.timeout = XR_INFINITE_DURATION;
		checkXr(xrWaitSwapchainImage(swapchain.handle, &waitInfoImg),
				"Failed to wait for OpenXR swapchain image.");

		projectionViews[i].pose = views[i].pose;
		projectionViews[i].fov = views[i].fov;
		projectionViews[i].subImage.swapchain = swapchain.handle;
		projectionViews[i].subImage.imageRect.offset = {0, 0};
		projectionViews[i].subImage.imageRect.extent = {swapchain.width, swapchain.height};
		projectionViews[i].subImage.imageArrayIndex = 0;
	}

	return true;
}

void OpenXRManager::endFrame() {
	if (!frameBegun || session == XR_NULL_HANDLE) {
		return;
	}

	if (shouldRender) {
		for (size_t i = 0; i < swapchains.size(); ++i) {
			XrSwapchainImageReleaseInfo releaseInfo{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
			xrReleaseSwapchainImage(swapchains[i].handle, &releaseInfo);
		}
	}

	XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
	layer.space = appSpace;
	layer.viewCount = static_cast<uint32_t>(projectionViews.size());
	layer.views = projectionViews.data();

	const XrCompositionLayerBaseHeader* layers[] = {
		reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer)
	};
	XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
	endInfo.displayTime = frameState.predictedDisplayTime;
	endInfo.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
	endInfo.layerCount = shouldRender ? 1u : 0u;
	endInfo.layers = shouldRender ? layers : nullptr;
	checkXr(xrEndFrame(session, &endInfo), "Failed to end OpenXR frame.");

	frameBegun = false;
}

bool OpenXRManager::shouldRenderFrame() const {
	return shouldRender;
}

size_t OpenXRManager::getViewCount() const {
	return swapchains.size();
}

VkFormat OpenXRManager::getSwapchainFormat(size_t viewIndex) const {
	return static_cast<VkFormat>(swapchains[viewIndex].format);
}

VkExtent2D OpenXRManager::getSwapchainExtent(size_t viewIndex) const {
	VkExtent2D extent{};
	extent.width = static_cast<uint32_t>(swapchains[viewIndex].width);
	extent.height = static_cast<uint32_t>(swapchains[viewIndex].height);
	return extent;
}

size_t OpenXRManager::getSwapchainImageCount(size_t viewIndex) const {
	return swapchains[viewIndex].images.size();
}

VkImage OpenXRManager::getSwapchainImage(size_t viewIndex, uint32_t imageIndex) const {
	return swapchains[viewIndex].images[imageIndex].image;
}

uint32_t OpenXRManager::getCurrentImageIndex(size_t viewIndex) const {
	return currentImageIndices[viewIndex];
}

std::vector<VREyeConfig> OpenXRManager::getViewProjectionMatrices() const {
	return {};
}

const std::vector<const char*>& OpenXRManager::getRequiredInstanceExtensions() const {
	return instanceExtensions;
}

const std::vector<const char*>& OpenXRManager::getRequiredDeviceExtensions() const {
	return deviceExtensions;
}

uint32_t OpenXRManager::getMinVulkanApiVersion() const {
	return minVulkanApiVersion;
}

VkPhysicalDevice OpenXRManager::getVulkanPhysicalDevice(VkInstance vkInstance) const {
	VkPhysicalDevice device = VK_NULL_HANDLE;
	XrResult result = XR_ERROR_FUNCTION_UNSUPPORTED;
	if (useVulkanEnable2 && xrGetVulkanGraphicsDevice2KHR) {
		XrVulkanGraphicsDeviceGetInfoKHR getInfo{XR_TYPE_VULKAN_GRAPHICS_DEVICE_GET_INFO_KHR};
		getInfo.systemId = systemId;
		getInfo.vulkanInstance = vkInstance;
		result = xrGetVulkanGraphicsDevice2KHR(instance, &getInfo, &device);
	} else if (xrGetVulkanGraphicsDeviceKHR) {
		result = xrGetVulkanGraphicsDeviceKHR(instance, systemId, vkInstance, &device);
	}
	if (XR_FAILED(result)) {
		throw std::runtime_error("Failed to get OpenXR Vulkan graphics device. XrResult=" + std::to_string(result));
	}
	return device;
}

bool OpenXRManager::supportsVulkanEnable2() const {
	return useVulkanEnable2;
}

VkInstance OpenXRManager::createVulkanInstance(const VkInstanceCreateInfo& createInfo) const {
	if (!useVulkanEnable2 || !xrCreateVulkanInstanceKHR) {
		throw std::runtime_error("OpenXR Vulkan enable2 is not available.");
	}
	XrVulkanInstanceCreateInfoKHR xrCreateInfo{XR_TYPE_VULKAN_INSTANCE_CREATE_INFO_KHR};
	xrCreateInfo.systemId = systemId;
	xrCreateInfo.pfnGetInstanceProcAddr = vkGetInstanceProcAddr;
	xrCreateInfo.vulkanCreateInfo = &createInfo;
	xrCreateInfo.vulkanAllocator = nullptr;

	VkInstance instanceOut = VK_NULL_HANDLE;
	VkResult vkResult = VK_ERROR_INITIALIZATION_FAILED;
	XrResult xrResult = xrCreateVulkanInstanceKHR(instance, &xrCreateInfo, &instanceOut, &vkResult);
	if (XR_FAILED(xrResult) || vkResult != VK_SUCCESS) {
		throw std::runtime_error("Failed to create Vulkan instance via OpenXR. XrResult=" +
								 std::to_string(xrResult) + " VkResult=" + std::to_string(vkResult));
	}
	return instanceOut;
}

VkDevice OpenXRManager::createVulkanDevice(VkPhysicalDevice physicalDevice, const VkDeviceCreateInfo& createInfo) const {
	if (!useVulkanEnable2 || !xrCreateVulkanDeviceKHR) {
		throw std::runtime_error("OpenXR Vulkan enable2 is not available.");
	}
	XrVulkanDeviceCreateInfoKHR xrCreateInfo{XR_TYPE_VULKAN_DEVICE_CREATE_INFO_KHR};
	xrCreateInfo.systemId = systemId;
	xrCreateInfo.pfnGetInstanceProcAddr = vkGetInstanceProcAddr;
	xrCreateInfo.vulkanPhysicalDevice = physicalDevice;
	xrCreateInfo.vulkanCreateInfo = &createInfo;
	xrCreateInfo.vulkanAllocator = nullptr;

	VkDevice deviceOut = VK_NULL_HANDLE;
	VkResult vkResult = VK_ERROR_INITIALIZATION_FAILED;
	XrResult xrResult = xrCreateVulkanDeviceKHR(instance, &xrCreateInfo, &deviceOut, &vkResult);
	if (XR_FAILED(xrResult) || vkResult != VK_SUCCESS) {
		throw std::runtime_error("Failed to create Vulkan device via OpenXR. XrResult=" +
								 std::to_string(xrResult) + " VkResult=" + std::to_string(vkResult));
	}
	return deviceOut;
}

void OpenXRManager::loadExtensionFunctions() {
	XrResult r1 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanInstanceExtensionsKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanInstanceExtensionsKHR));
	XrResult r2 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanDeviceExtensionsKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanDeviceExtensionsKHR));
	XrResult r3 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanGraphicsDeviceKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanGraphicsDeviceKHR));
	XrResult r4 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanGraphicsRequirementsKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanGraphicsRequirementsKHR));
	XrResult r5 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanGraphicsDevice2KHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanGraphicsDevice2KHR));
	XrResult r6 = xrGetInstanceProcAddr(instance,
						  "xrGetVulkanGraphicsRequirements2KHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrGetVulkanGraphicsRequirements2KHR));
	XrResult r7 = xrGetInstanceProcAddr(instance,
						  "xrCreateVulkanInstanceKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrCreateVulkanInstanceKHR));
	XrResult r8 = xrGetInstanceProcAddr(instance,
						  "xrCreateVulkanDeviceKHR",
						  reinterpret_cast<PFN_xrVoidFunction*>(&xrCreateVulkanDeviceKHR));
	Logging::log("OpenXR Vulkan function results: " + std::to_string(r1) + ", " +
				 std::to_string(r2) + ", " + std::to_string(r3) + ", " +
				 std::to_string(r4) + ", " + std::to_string(r5) + ", " +
				 std::to_string(r6) + ", " + std::to_string(r7) + ", " +
				 std::to_string(r8));
	bool hasCore = xrGetVulkanInstanceExtensionsKHR && xrGetVulkanDeviceExtensionsKHR;
	bool hasEnable1 = xrGetVulkanGraphicsDeviceKHR && xrGetVulkanGraphicsRequirementsKHR;
	bool hasEnable2 = xrGetVulkanGraphicsDevice2KHR && xrGetVulkanGraphicsRequirements2KHR &&
				  xrCreateVulkanInstanceKHR && xrCreateVulkanDeviceKHR;

	if (!useVulkanEnable2 && !hasCore) {
		throw std::runtime_error("Failed to load OpenXR Vulkan extension functions (instance/device extensions).");
	}
	if (useVulkanEnable2 && !hasEnable2) {
		throw std::runtime_error("Failed to load OpenXR Vulkan enable2 functions.");
	}
	if (!useVulkanEnable2 && !hasEnable1) {
		throw std::runtime_error("Failed to load OpenXR Vulkan enable1 functions.");
	}
}

void OpenXRManager::destroySwapchains() {
	for (auto& swapchain : swapchains) {
		if (swapchain.handle != XR_NULL_HANDLE) {
			xrDestroySwapchain(swapchain.handle);
			swapchain.handle = XR_NULL_HANDLE;
		}
		swapchain.images.clear();
	}
	swapchains.clear();
	currentImageIndices.clear();
}

