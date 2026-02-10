#pragma once
#include <vulkan/vulkan.h>

class PlaneMesh {
public:
    void create(VkDevice device);
    void destroy(VkDevice device);
    VkBuffer getVertexBuffer() const;
private:
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
};
