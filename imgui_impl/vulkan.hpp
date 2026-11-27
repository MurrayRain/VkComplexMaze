#ifndef VULKANIMGUI_HPP
#define VULKANIMGUI_HPP
#include <glm/glm.hpp>

#include "../imgui/imgui.h"
#include "../vulkan/mesh.hpp"
#include "../vulkan/image.hpp"
#ifdef _MSC_VER
#undef CreateFont
#endif
namespace vulkan{
    class ImGui{
        struct{
            vk::Pipeline pipeline;
            vk::PipelineLayout layout;
        }pipelines;
        vulkan::Image mFont;
        uint32_t imageCount;
        vk::DescriptorSet mSet;
        vk::Sampler mFontSampler;
        std::vector<vulkan::Mesh>mRect;
        vk::DescriptorSetLayout mSetLayout;
        void CreatePipelineLayout(vk::Device device);
        void SetupDescriptorSetLayout(vk::Device device);
        void CreateFontsTexture(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool);
        void SetupRenderState(vk::CommandBuffer command, ImDrawData* draw_data, uint32_t currentFrame, int fb_width, int fb_height);
    public:
        ImGui(/* args */);
        ~ImGui();
        void Cleanup(vk::Device device, vma::Allocator allocator);
        void Setup(vk::Device device, uint32_t imageCount, vk::DescriptorPool pool);

        void CreatePipeline(vk::Device device, vk::Format swapchain, vk::Format depth, vk::RenderPass renderPass, vk::PipelineCache cache = VK_NULL_HANDLE, vk::SampleCountFlagBits sampleCount = vk::SampleCountFlagBits::e1);

        void CreateFont(vk::Device device, vma::Allocator allocator, const std::string font, vk::Queue graphics, vk::CommandPool pool);

        void RenderDrawData(vk::CommandBuffer command, vma::Allocator allocator, ImDrawData* draw_data);
    };
}
#endif