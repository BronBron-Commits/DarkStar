cmake_minimum_required(VERSION 3.16)
project(DarkStar)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

# Vulkan
set(VULKAN_SDK "$ENV{VULKAN_SDK}")
if(VULKAN_SDK)
    set(Vulkan_INCLUDE_DIR "${VULKAN_SDK}/Include")
    set(Vulkan_LIBRARY "${VULKAN_SDK}/Lib/vulkan-1.lib")
    set(GLSLANG_VALIDATOR "${VULKAN_SDK}/Bin/glslangValidator.exe")
    set(GLSLC "${VULKAN_SDK}/Bin/glslc.exe")
else()
    set(Vulkan_INCLUDE_DIR "C:/VulkanSDK/1.4.341.1/Include")
    set(Vulkan_LIBRARY "C:/VulkanSDK/1.4.341.1/Lib/vulkan-1.lib")
    set(GLSLANG_VALIDATOR "C:/VulkanSDK/1.4.341.1/Bin/glslangValidator.exe")
    set(GLSLC "C:/VulkanSDK/1.4.341.1/Bin/glslc.exe")
endif()

# Add project directories
include_directories(
    ${Vulkan_INCLUDE_DIR}
    ${CMAKE_SOURCE_DIR}
)

# GLFW
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

# GLM (header-only)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

# OpenXR
set(OPENXR_BUILD_LOADER ON CACHE BOOL "" FORCE)
set(OPENXR_BUILD_API_LAYERS OFF CACHE BOOL "" FORCE)
set(OPENXR_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(OPENXR_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    openxr_sdk
    GIT_REPOSITORY https://github.com/KhronosGroup/OpenXR-SDK.git
    GIT_TAG release-1.1.54
)
FetchContent_MakeAvailable(openxr_sdk)

# Source files
add_executable(DarkStar
    main.cpp
    vr_runtime/OpenXRManager.cpp
    vr_runtime/VRInput.cpp
    vr_runtime/VREyeConfig.cpp
    graphics/VulkanInstance.cpp
    graphics/VulkanSwapchain.cpp
    graphics/VulkanPipeline.cpp
    graphics/VulkanBuffers.cpp
    graphics/VulkanShader.cpp
    graphics/VulkanRenderer.cpp
    scene/PlaneMesh.cpp
    scene/Material.cpp
    scene/Light.cpp
    utils/Math.cpp
    utils/VulkanHelpers.cpp
    utils/Logging.cpp
)

# Shaders
set(SHADER_SOURCE_DIR ${CMAKE_SOURCE_DIR}/shaders)
set(SHADER_BINARY_DIR ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADER_BINARY_DIR})

add_custom_target(DarkStarShaders
    COMMAND ${GLSLC} --target-env=vulkan1.0 -o ${SHADER_BINARY_DIR}/triangle.vert.spv ${SHADER_SOURCE_DIR}/triangle.vert
    COMMAND ${GLSLC} --target-env=vulkan1.0 -o ${SHADER_BINARY_DIR}/triangle.frag.spv ${SHADER_SOURCE_DIR}/triangle.frag
    DEPENDS ${SHADER_SOURCE_DIR}/triangle.vert ${SHADER_SOURCE_DIR}/triangle.frag
)
add_dependencies(DarkStar DarkStarShaders)

target_link_libraries(DarkStar PRIVATE ${Vulkan_LIBRARY} glfw openxr_loader glm::glm)

target_compile_definitions(DarkStar PRIVATE _CRT_FUNCTIONS_REQUIRED=1)
target_compile_definitions(DarkStar PRIVATE XR_USE_PLATFORM_WIN32 XR_USE_GRAPHICS_API_VULKAN)
target_compile_options(DarkStar PRIVATE /FI${CMAKE_SOURCE_DIR}/utils/ForceInclude.h)
