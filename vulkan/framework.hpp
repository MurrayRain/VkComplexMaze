#ifndef VULKAN_FRAME_H
#define VULKAN_FRAME_H
#include <assert.h>
#include "image.hpp"
#include <spdlog/spdlog.h>
#define VK_CHECK_LOG(x)                                                 \
do{                                                               \
        vk::Result err = x;                                           \
        if (err != vk::Result::eSuccess){                                       \
                spdlog::error("vulkan error:in function {}, line {}, information {}", __FUNCTION__, __LINE__, cvmx_chip_type_to_string(err)); \
        }                                                    \
} while (0)
#define VK_CHECK(x)                                                 \
do{                                                               \
        vk::Result err = x;                                           \
        if (err != vk::Result::eSuccess){                                       \
                printf("vulkan error:in function %s line %d information %s\n", __FUNCTION__, __LINE__, cvmx_chip_type_to_string(err)); \
                assert(0);           \
        }                                                    \
} while (0)

const char *cvmx_chip_type_to_string(vk::Result type);
namespace vulkan{
        namespace framework{
                void BeginRenderPassForShadow(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents = vk::SubpassContents::eInline);
                void BeginRenderPass(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents = vk::SubpassContents::eInline, const vk::ClearColorValue&clear = {.01f, .01f, .01f, 1.0f});
                void BeginRenderPassForMSAA(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents = vk::SubpassContents::eInline, const vk::ClearColorValue&clear = {.01f, .01f, .01f, 1.0f});

                void BeginRendering(vk::CommandBuffer command, Image&depth, const vk::Extent2D&windowSize, vk::RenderingFlags flags = {});
                void BeginRendering(vk::CommandBuffer command, Image&swapchain, Image&depth, const vk::Extent2D&windowSize, const vk::ClearColorValue&clear = {.01f, .01f, .01f, 1.0f}, vk::RenderingFlags flags = {});
                void BeginRendering(vk::CommandBuffer command, Image&swapchain, Image&multiSampled, Image&depth, const vk::Extent2D&windowSize, const vk::ClearColorValue&clear = {.01f, .01f, .01f, 1.0f}, vk::RenderingFlags flags = {});

                vk::CommandBuffer BeginSingleTimeCommands(vk::Device device, const vk::CommandPool&pool);

                vk::Sampler CreateTextureSampler(vk::Device device, vk::SamplerAddressMode addressMode = vk::SamplerAddressMode::eRepeat, vk::Filter filter = vk::Filter::eLinear);

                void EndRendering(vk::CommandBuffer command, Image&swapchain);
                void EndSingleTimeCommands(vk::CommandBuffer command, vk::Queue queue, vk::Device device, const vk::CommandPool&pool);
                
                vk::Result Present(uint32_t imageIndex, vk::SwapchainKHR swapchain, const vk::Queue present, const vk::Semaphore&renderComplete);
                
                void Submit(const vk::CommandBuffer&commandbuffers, vk::Queue graphics, const vk::Semaphore&imageAcquired, const vk::Semaphore&renderComplete, const vk::Fence&fence);

		void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Buffer> &buffer, vk::DescriptorSet &destSet);
		void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Image> &image, vk::DescriptorSet &destSet, const vk::Sampler &sampler = {}, bool shaderreadonlay = true);
		void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Buffer> &buffer, const std::vector<vulkan::Image> &image, vk::DescriptorSet &destSet, const vk::Sampler &sampler = {}, bool shaderreadonlay = true);
        };
}
#endif