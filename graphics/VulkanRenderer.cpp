#include "VulkanRenderer.h"
#include "vr_runtime/OpenXRManager.h"
#include "utils/Logging.h"
#include <GLFW/glfw3.h>
#include <array>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct QueueFamilyIndices {
	bool hasGraphics = false;
	bool hasPresent = false;
	uint32_t graphicsFamily = 0;
	uint32_t presentFamily = 0;
};

QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
	QueueFamilyIndices indices;

	uint32_t queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
	std::vector<VkQueueFamilyProperties> families(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, families.data());

	for (uint32_t i = 0; i < queueFamilyCount; ++i) {
		if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			indices.hasGraphics = true;
			indices.graphicsFamily = i;
		}

		VkBool32 presentSupport = VK_FALSE;
		vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
		if (presentSupport) {
			indices.hasPresent = true;
			indices.presentFamily = i;
		}

		if (indices.hasGraphics && indices.hasPresent) {
			break;
		}
	}

	return indices;
}

QueueFamilyIndices findGraphicsQueueFamily(VkPhysicalDevice device) {
	QueueFamilyIndices indices;

	uint32_t queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
	std::vector<VkQueueFamilyProperties> families(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, families.data());

	for (uint32_t i = 0; i < queueFamilyCount; ++i) {
		if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			indices.hasGraphics = true;
			indices.graphicsFamily = i;
			indices.hasPresent = true;
			indices.presentFamily = i;
			break;
		}
	}

	return indices;
}

bool checkDeviceExtensionSupport(VkPhysicalDevice device, const std::set<std::string>& requiredExtensions) {
	uint32_t extensionCount = 0;
	vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
	std::vector<VkExtensionProperties> extensions(extensionCount);
	vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());

	std::set<std::string> required = requiredExtensions;
	for (const auto& ext : extensions) {
		required.erase(ext.extensionName);
	}
	return required.empty();
}

bool isDeviceSuitable(VkPhysicalDevice device,
						 VkSurfaceKHR surface,
						 const std::set<std::string>& requiredExtensions,
						 QueueFamilyIndices& outIndices) {
	outIndices = findQueueFamilies(device, surface);
	if (!outIndices.hasGraphics || !outIndices.hasPresent) {
		return false;
	}

	if (!checkDeviceExtensionSupport(device, requiredExtensions)) {
		return false;
	}

	uint32_t formatCount = 0;
	uint32_t presentCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
	vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentCount, nullptr);
	return formatCount > 0 && presentCount > 0;
}

bool isDeviceSuitableHeadless(VkPhysicalDevice device,
							const std::set<std::string>& requiredExtensions,
							QueueFamilyIndices& outIndices) {
	outIndices = findGraphicsQueueFamily(device);
	if (!outIndices.hasGraphics) {
		return false;
	}
	return checkDeviceExtensionSupport(device, requiredExtensions);
}

VkRenderPass createRenderPass(VkDevice device, VkFormat format) {
	VkAttachmentDescription colorAttachment{};
	colorAttachment.format = format;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	VkAttachmentReference colorAttachmentRef{};
	colorAttachmentRef.attachment = 0;
	colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpass{};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorAttachmentRef;

	VkSubpassDependency dependency{};
	dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	dependency.dstSubpass = 0;
	dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

	VkRenderPassCreateInfo renderPassInfo{};
	renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	renderPassInfo.attachmentCount = 1;
	renderPassInfo.pAttachments = &colorAttachment;
	renderPassInfo.subpassCount = 1;
	renderPassInfo.pSubpasses = &subpass;
	renderPassInfo.dependencyCount = 1;
	renderPassInfo.pDependencies = &dependency;

	VkRenderPass renderPass = VK_NULL_HANDLE;
	if (vkCreateRenderPass(device, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create render pass.");
	}
	return renderPass;
}

VkRenderPass createRenderPassWithFinalLayout(VkDevice device, VkFormat format, VkImageLayout finalLayout) {
	VkAttachmentDescription colorAttachment{};
	colorAttachment.format = format;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachment.finalLayout = finalLayout;

	VkAttachmentReference colorAttachmentRef{};
	colorAttachmentRef.attachment = 0;
	colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpass{};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorAttachmentRef;

	VkSubpassDependency dependency{};
	dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	dependency.dstSubpass = 0;
	dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

	VkRenderPassCreateInfo renderPassInfo{};
	renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	renderPassInfo.attachmentCount = 1;
	renderPassInfo.pAttachments = &colorAttachment;
	renderPassInfo.subpassCount = 1;
	renderPassInfo.pSubpasses = &subpass;
	renderPassInfo.dependencyCount = 1;
	renderPassInfo.pDependencies = &dependency;

	VkRenderPass renderPass = VK_NULL_HANDLE;
	if (vkCreateRenderPass(device, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create render pass.");
	}
	return renderPass;
}

std::vector<VkFramebuffer> createFramebuffers(VkDevice device,
											   VkRenderPass renderPass,
											   VkExtent2D extent,
											   const std::vector<VkImageView>& views) {
	std::vector<VkFramebuffer> buffers(views.size());
	for (size_t i = 0; i < views.size(); ++i) {
		VkImageView attachments[] = {views[i]};

		VkFramebufferCreateInfo framebufferInfo{};
		framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebufferInfo.renderPass = renderPass;
		framebufferInfo.attachmentCount = 1;
		framebufferInfo.pAttachments = attachments;
		framebufferInfo.width = extent.width;
		framebufferInfo.height = extent.height;
		framebufferInfo.layers = 1;

		if (vkCreateFramebuffer(device, &framebufferInfo, nullptr, &buffers[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create framebuffer.");
		}
	}
	return buffers;
}

VkImageView createImageView(VkDevice device, VkImage image, VkFormat format) {
	VkImageViewCreateInfo viewInfo{};
	viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	viewInfo.image = image;
	viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	viewInfo.format = format;
	viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
	viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
	viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
	viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
	viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	viewInfo.subresourceRange.baseMipLevel = 0;
	viewInfo.subresourceRange.levelCount = 1;
	viewInfo.subresourceRange.baseArrayLayer = 0;
	viewInfo.subresourceRange.layerCount = 1;

	VkImageView view = VK_NULL_HANDLE;
	if (vkCreateImageView(device, &viewInfo, nullptr, &view) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create swapchain image view.");
	}
	return view;
}

VkCommandPool createCommandPool(VkDevice device, uint32_t graphicsFamily) {
	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = graphicsFamily;

	VkCommandPool pool = VK_NULL_HANDLE;
	if (vkCreateCommandPool(device, &poolInfo, nullptr, &pool) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create command pool.");
	}
	return pool;
}

std::vector<VkCommandBuffer> allocateCommandBuffers(VkDevice device, VkCommandPool pool, size_t count) {
	std::vector<VkCommandBuffer> buffers(count);
	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.commandPool = pool;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = static_cast<uint32_t>(count);

	if (vkAllocateCommandBuffers(device, &allocInfo, buffers.data()) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate command buffers.");
	}
	return buffers;
}

void recordCommandBuffer(VkCommandBuffer buffer,
						 VkRenderPass renderPass,
						 VkFramebuffer framebuffer,
						 VkExtent2D extent,
						 VkPipeline pipeline) {
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	if (vkBeginCommandBuffer(buffer, &beginInfo) != VK_SUCCESS) {
		throw std::runtime_error("Failed to begin recording command buffer.");
	}

	VkClearValue clearColor{};
	clearColor.color.float32[0] = 0.02f;
	clearColor.color.float32[1] = 0.02f;
	clearColor.color.float32[2] = 0.05f;
	clearColor.color.float32[3] = 1.0f;

	VkRenderPassBeginInfo renderPassInfo{};
	renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	renderPassInfo.renderPass = renderPass;
	renderPassInfo.framebuffer = framebuffer;
	renderPassInfo.renderArea.offset = {0, 0};
	renderPassInfo.renderArea.extent = extent;
	renderPassInfo.clearValueCount = 1;
	renderPassInfo.pClearValues = &clearColor;

	vkCmdBeginRenderPass(buffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
	vkCmdBindPipeline(buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
	vkCmdDraw(buffer, 3, 1, 0, 0);
	vkCmdEndRenderPass(buffer);

	if (vkEndCommandBuffer(buffer) != VK_SUCCESS) {
		throw std::runtime_error("Failed to record command buffer.");
	}
}

void createSemaphores(VkDevice device, VkSemaphore* semaphores, size_t count) {
	VkSemaphoreCreateInfo semaphoreInfo{};
	semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	for (size_t i = 0; i < count; ++i) {
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &semaphores[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create semaphore.");
		}
	}
}

void createFences(VkDevice device, VkFence* fences, size_t count) {

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for (size_t i = 0; i < count; ++i) {
		if (vkCreateFence(device, &fenceInfo, nullptr, &fences[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create fence.");
		}
	}
}
}

void VulkanRenderer::initialize(GLFWwindow* windowHandle,
							const std::vector<const char*>& requiredInstanceExtensions,
							const std::vector<const char*>& requiredDeviceExtensions,
							uint32_t apiVersion,
							OpenXRManager* xrManager) {
	window = windowHandle;
	desktopSwapchainEnabled = (window != nullptr);
	xrSwapchainEnabled = false;

	uint32_t glfwExtensionCount = 0;
	const char** glfwExtensions = nullptr;
	if (desktopSwapchainEnabled) {
		glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
	}
	std::set<std::string> instanceExtensionSet;
	for (const char* ext : requiredInstanceExtensions) {
		if (!ext || ext[0] == '\0') {
			continue;
		}
		std::string name(ext);
		if (name.rfind("VK_", 0) != 0) {
			continue;
		}
		instanceExtensionSet.insert(name);
	}
	if (desktopSwapchainEnabled) {
		for (uint32_t i = 0; i < glfwExtensionCount; ++i) {
			instanceExtensionSet.insert(glfwExtensions[i]);
		}
	}
	std::vector<std::string> instanceExtensionStorage;
	std::vector<const char*> extensions;
	instanceExtensionStorage.reserve(instanceExtensionSet.size());
	for (const auto& ext : instanceExtensionSet) {
		instanceExtensionStorage.push_back(ext);
		extensions.push_back(instanceExtensionStorage.back().c_str());
	}

	instance.initialize(extensions, apiVersion, xrManager);

	if (desktopSwapchainEnabled) {
		if (glfwCreateWindowSurface(instance.getInstance(), window, nullptr, &surface) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create Vulkan surface.");
		}
	}

	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(instance.getInstance(), &deviceCount, nullptr);
	if (deviceCount == 0) {
		throw std::runtime_error("Failed to find Vulkan-capable GPUs.");
	}

	std::vector<VkPhysicalDevice> devices(deviceCount);
	vkEnumeratePhysicalDevices(instance.getInstance(), &deviceCount, devices.data());

	std::set<std::string> deviceExtensionSet(requiredDeviceExtensions.begin(), requiredDeviceExtensions.end());
	if (desktopSwapchainEnabled) {
		deviceExtensionSet.insert(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
	}

	QueueFamilyIndices indices;
	if (xrManager) {
		physicalDevice = xrManager->getVulkanPhysicalDevice(instance.getInstance());
	}
	for (const auto& candidate : devices) {
		if (physicalDevice != VK_NULL_HANDLE && candidate != physicalDevice) {
			continue;
		}
		bool suitable = false;
		if (desktopSwapchainEnabled) {
			suitable = isDeviceSuitable(candidate, surface, deviceExtensionSet, indices);
		} else {
			suitable = isDeviceSuitableHeadless(candidate, deviceExtensionSet, indices);
		}
		if (suitable) {
			physicalDevice = candidate;
			graphicsFamily = indices.graphicsFamily;
			presentFamily = indices.presentFamily;
			break;
		}
	}

	if (physicalDevice == VK_NULL_HANDLE) {
		throw std::runtime_error("Failed to find a suitable GPU.");
	}

	std::set<uint32_t> uniqueFamilies{graphicsFamily, presentFamily};
	std::vector<VkDeviceQueueCreateInfo> queueInfos;
	float queuePriority = 1.0f;
	for (uint32_t family : uniqueFamilies) {
		VkDeviceQueueCreateInfo queueInfo{};
		queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueInfo.queueFamilyIndex = family;
		queueInfo.queueCount = 1;
		queueInfo.pQueuePriorities = &queuePriority;
		queueInfos.push_back(queueInfo);
	}

	VkPhysicalDeviceFeatures supportedFeatures{};
	vkGetPhysicalDeviceFeatures(physicalDevice, &supportedFeatures);
	VkPhysicalDeviceFeatures deviceFeatures{};
	if (supportedFeatures.shaderStorageImageMultisample) {
		deviceFeatures.shaderStorageImageMultisample = VK_TRUE;
	} else {
		Logging::log("Warning: shaderStorageImageMultisample not supported. If shader validation fails, recompile SPIR-V.");
	}

	VkDeviceCreateInfo deviceInfo{};
	deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceInfo.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
	deviceInfo.pQueueCreateInfos = queueInfos.data();
	deviceInfo.pEnabledFeatures = &deviceFeatures;
	std::vector<const char*> deviceExtensions;
	std::vector<std::string> deviceExtensionStorage;
	deviceExtensionStorage.reserve(deviceExtensionSet.size());
	for (const auto& ext : deviceExtensionSet) {
		deviceExtensionStorage.push_back(ext);
		deviceExtensions.push_back(deviceExtensionStorage.back().c_str());
	}
	deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
	deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();
	deviceInfo.enabledLayerCount = 0;

	if (xrManager && xrManager->supportsVulkanEnable2()) {
		device = xrManager->createVulkanDevice(physicalDevice, deviceInfo);
	} else {
		if (vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create logical device.");
		}
	}

	vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
	vkGetDeviceQueue(device, presentFamily, 0, &presentQueue);

	if (desktopSwapchainEnabled) {
		swapchain.create(physicalDevice, device, surface, window, graphicsFamily, presentFamily);
		renderPass = createRenderPass(device, swapchain.getFormat());
		framebuffers = createFramebuffers(device, renderPass, swapchain.getExtent(), swapchain.getImageViews());
		commandPool = createCommandPool(device, graphicsFamily);
		commandBuffers = allocateCommandBuffers(device, commandPool, framebuffers.size());
		pipeline.create(device,
						renderPass,
						swapchain.getExtent(),
						"build/shaders/triangle.vert.spv",
						"build/shaders/triangle.frag.spv");
		createSemaphores(device, imageAvailableSemaphores.data(), kMaxFramesInFlight);
		renderFinishedSemaphores.resize(framebuffers.size());
		createSemaphores(device, renderFinishedSemaphores.data(), renderFinishedSemaphores.size());
		createFences(device, inFlightFences.data(), kMaxFramesInFlight);
		imagesInFlight.resize(framebuffers.size(), VK_NULL_HANDLE);
	}
}

void VulkanRenderer::initializeOpenXRTargets(OpenXRManager& xrManager) {
	const size_t viewCount = xrManager.getViewCount();
	if (viewCount == 0) {
		return;
	}

	xrSwapchainEnabled = true;
	if (commandPool == VK_NULL_HANDLE) {
		commandPool = createCommandPool(device, graphicsFamily);
	}

	xrTargets.clear();
	xrTargets.resize(viewCount);

	for (size_t viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
		XrSwapchainTarget& target = xrTargets[viewIndex];
		target.format = xrManager.getSwapchainFormat(viewIndex);
		target.extent = xrManager.getSwapchainExtent(viewIndex);
		target.renderPass = createRenderPassWithFinalLayout(device, target.format, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

		const size_t imageCount = xrManager.getSwapchainImageCount(viewIndex);
		target.imageViews.clear();
		target.imageViews.reserve(imageCount);
		for (size_t i = 0; i < imageCount; ++i) {
			VkImage image = xrManager.getSwapchainImage(viewIndex, static_cast<uint32_t>(i));
			target.imageViews.push_back(createImageView(device, image, target.format));
		}

		target.framebuffers = createFramebuffers(device, target.renderPass, target.extent, target.imageViews);
		target.commandBuffers = allocateCommandBuffers(device, commandPool, target.framebuffers.size());
		target.pipeline.create(device,
							 target.renderPass,
							 target.extent,
							 "build/shaders/triangle.vert.spv",
							 "build/shaders/triangle.frag.spv");
	}
}

void VulkanRenderer::shutdown() {
	if (device != VK_NULL_HANDLE) {
		vkDeviceWaitIdle(device);
	}

	if (desktopSwapchainEnabled) {
		for (int i = 0; i < kMaxFramesInFlight; ++i) {
			if (imageAvailableSemaphores[i] != VK_NULL_HANDLE) {
				vkDestroySemaphore(device, imageAvailableSemaphores[i], nullptr);
				imageAvailableSemaphores[i] = VK_NULL_HANDLE;
			}
			if (inFlightFences[i] != VK_NULL_HANDLE) {
				vkDestroyFence(device, inFlightFences[i], nullptr);
				inFlightFences[i] = VK_NULL_HANDLE;
			}
		}
		for (size_t i = 0; i < renderFinishedSemaphores.size(); ++i) {
			if (renderFinishedSemaphores[i] != VK_NULL_HANDLE) {
				vkDestroySemaphore(device, renderFinishedSemaphores[i], nullptr);
			}
		}
		imagesInFlight.clear();

		for (VkFramebuffer framebuffer : framebuffers) {
			vkDestroyFramebuffer(device, framebuffer, nullptr);
		}
		framebuffers.clear();

		pipeline.destroy(device);

		if (renderPass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, renderPass, nullptr);
			renderPass = VK_NULL_HANDLE;
		}

		swapchain.destroy();
	}

	if (xrSwapchainEnabled) {
		for (auto& target : xrTargets) {
			for (VkFramebuffer framebuffer : target.framebuffers) {
				vkDestroyFramebuffer(device, framebuffer, nullptr);
			}
			target.framebuffers.clear();

			for (VkImageView view : target.imageViews) {
				vkDestroyImageView(device, view, nullptr);
			}
			target.imageViews.clear();

			target.pipeline.destroy(device);

			if (target.renderPass != VK_NULL_HANDLE) {
				vkDestroyRenderPass(device, target.renderPass, nullptr);
				target.renderPass = VK_NULL_HANDLE;
			}
		}
		xrTargets.clear();
		xrSwapchainEnabled = false;
	}

	if (commandPool != VK_NULL_HANDLE) {
		vkDestroyCommandPool(device, commandPool, nullptr);
		commandPool = VK_NULL_HANDLE;
	}

	if (device != VK_NULL_HANDLE) {
		vkDestroyDevice(device, nullptr);
		device = VK_NULL_HANDLE;
	}

	if (surface != VK_NULL_HANDLE) {
		vkDestroySurfaceKHR(instance.getInstance(), surface, nullptr);
		surface = VK_NULL_HANDLE;
	}

	instance.shutdown();
}

void VulkanRenderer::renderFrame(OpenXRManager& xrManager) {
	if (xrSwapchainEnabled) {
		const size_t viewCount = xrTargets.size();
		for (size_t viewIndex = 0; viewIndex < viewCount; ++viewIndex) {
			XrSwapchainTarget& target = xrTargets[viewIndex];
			uint32_t imageIndex = xrManager.getCurrentImageIndex(viewIndex);
			VkCommandBuffer commandBuffer = target.commandBuffers[imageIndex];

			vkResetCommandBuffer(commandBuffer, 0);
			recordCommandBuffer(commandBuffer,
									target.renderPass,
									target.framebuffers[imageIndex],
									target.extent,
									target.pipeline.getPipeline());

			VkSubmitInfo submitInfo{};
			submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submitInfo.commandBufferCount = 1;
			submitInfo.pCommandBuffers = &commandBuffer;

			if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS) {
				throw std::runtime_error("Failed to submit OpenXR draw command buffer.");
			}
		}
		vkQueueWaitIdle(graphicsQueue);
		return;
	}

	if (!desktopSwapchainEnabled) {
		return;
	}

	vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

	uint32_t imageIndex = 0;
	VkResult result = vkAcquireNextImageKHR(device, swapchain.getSwapchain(), UINT64_MAX,
									imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);
	if (result != VK_SUCCESS) {
		return;
	}

	if (imagesInFlight[imageIndex] != VK_NULL_HANDLE) {
		vkWaitForFences(device, 1, &imagesInFlight[imageIndex], VK_TRUE, UINT64_MAX);
	}
	imagesInFlight[imageIndex] = inFlightFences[currentFrame];

	vkResetFences(device, 1, &inFlightFences[currentFrame]);

	vkResetCommandBuffer(commandBuffers[imageIndex], 0);
	recordCommandBuffer(commandBuffers[imageIndex],
							renderPass,
							framebuffers[imageIndex],
							swapchain.getExtent(),
							pipeline.getPipeline());

	VkSemaphore waitSemaphores[] = {imageAvailableSemaphores[currentFrame]};
	VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
	VkSemaphore signalSemaphores[] = {renderFinishedSemaphores[imageIndex]};

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = waitSemaphores;
	submitInfo.pWaitDstStageMask = waitStages;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffers[imageIndex];
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = signalSemaphores;

	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame]) != VK_SUCCESS) {
		throw std::runtime_error("Failed to submit draw command buffer.");
	}

	VkSwapchainKHR swapchains[] = {swapchain.getSwapchain()};
	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = signalSemaphores;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapchains;
	presentInfo.pImageIndices = &imageIndex;

	vkQueuePresentKHR(presentQueue, &presentInfo);
	currentFrame = (currentFrame + 1) % kMaxFramesInFlight;
}

VkInstance VulkanRenderer::getInstance() const { return instance.getInstance(); }
VkPhysicalDevice VulkanRenderer::getPhysicalDevice() const { return physicalDevice; }
VkDevice VulkanRenderer::getDevice() const { return device; }
uint32_t VulkanRenderer::getGraphicsFamily() const { return graphicsFamily; }
VkQueue VulkanRenderer::getGraphicsQueue() const { return graphicsQueue; }
