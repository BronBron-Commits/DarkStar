#include "vr_runtime/OpenXRManager.h"
#include "graphics/VulkanRenderer.h"
#include "utils/Logging.h"

int main() {
    try {
        Logging::log("DarkStar starting...");

    // Initialize OpenXR runtime (instance/system only)
    OpenXRManager xrManager;
    xrManager.initialize();

    // Initialize Vulkan renderer
    VulkanRenderer renderer;
    renderer.initialize(nullptr,
                        xrManager.getRequiredInstanceExtensions(),
                        xrManager.getRequiredDeviceExtensions(),
                        xrManager.getMinVulkanApiVersion(),
                        &xrManager);

    // Create OpenXR session with Vulkan binding
    xrManager.initializeSession(renderer.getInstance(),
                                renderer.getPhysicalDevice(),
                                renderer.getDevice(),
                                renderer.getGraphicsFamily(),
                                renderer.getGraphicsQueue());

    xrManager.createSwapchains();
    renderer.initializeOpenXRTargets(xrManager);

    // Main loop
    while (!xrManager.shouldExit()) {
        xrManager.pollEvents();
        if (!xrManager.isSessionRunning()) {
            continue;
        }
        if (xrManager.beginFrame()) {
            if (xrManager.shouldRenderFrame()) {
                renderer.renderFrame(xrManager);
            }
            xrManager.endFrame();
        }
    }

    xrManager.shutdown();
    renderer.shutdown();
        Logging::log("DarkStar shutdown.");
        return 0;
    } catch (const std::exception& ex) {
        Logging::log(std::string("Fatal error: ") + ex.what());
    } catch (...) {
        Logging::log("Fatal error: unknown exception.");
    }
    return 1;
}
