#ifndef VULKAN_POOL_HPP
#define VULKAN_POOL_HPP
#include <vulkan/vulkan.hpp>
namespace vulkan{
    struct Pool{
        VkCommandPool command;
        vk::DescriptorPool descriptor;
    };
}
#endif
