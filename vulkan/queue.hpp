#ifndef VULKAN_QUEUE_HPP
#define VULKAN_QUEUE_HPP
#include <vulkan/vulkan.hpp>
namespace vulkan{
    struct Queue{
        // VkQueue video = VK_NULL_HANDLE;
        vk::Queue present = VK_NULL_HANDLE;
        vk::Queue graphics = VK_NULL_HANDLE;
        vk::Queue compute = VK_NULL_HANDLE;
    };
}
#endif