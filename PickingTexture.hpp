#ifndef PICKING_TEXTURE_INCLUDE_HPP
#define PICKING_TEXTURE_INCLUDE_HPP
#include <array>

#include <glm/glm.hpp>

#include "vulkan/pipeline.hpp"
#include "vulkan/framework.hpp"
#define DEPTH_FORMAT vk::Format::eD32SfloatS8Uint
#define COLOR_FORMAT vk::Format::eR32G32B32A32Sfloat

//目前改这个值也没什么用
#define PICKING_TEXTURE_CLEAR_SCREEN_VAL .1f
struct PixelInfo{
    glm::vec4 outColor = glm::vec4(PICKING_TEXTURE_CLEAR_SCREEN_VAL);
};
class PickingTexture{
    struct{
        vk::Extent2D size;
    }Rect;
    struct{
        vulkan::Image color;
        vulkan::Image depth;
        uint32_t width, height;
        vk::Semaphore semaphore;
        vk::Framebuffer frameBuffer;
        vk::RenderPass renderPass = VK_NULL_HANDLE;
    }offscreenPass;
    bool enableDymanicRendering;
    vk::CommandBuffer mCommand;
    vulkan::Image mIntermediateImage;
    vulkan::pipeline::Graphics offscreen;
    vk::SubresourceLayout subResourceLayout;
    void DestroyOffscreen(vk::Device device);
    void CreateOffscreenRenderpass(vk::Device device);
    void CreateOffscreen(const vulkan::Device&device, uint32_t windowWidth, uint32_t windowHeight);
public:
    PickingTexture();
    ~PickingTexture();
    void Cleanup(const vulkan::Device&device);
    void Setup(const vulkan::Device&device, const vulkan::Pool&pool, uint32_t scissorWidth, uint32_t scissorHeight);

    void RecordCommand(void(*Draw)(vk::CommandBuffer, const vk::Pipeline *, uint32_t));
    void DrawToOffscreen(vk::CommandBuffer command, void(*Draw)(vk::CommandBuffer, const vk::Pipeline *, uint32_t));
    // void DrawOffcreenTexture(vk::CommandBuffer command, VkRenderPass renderPass, VkFramebuffer frameBuffer, uint32_t windowWidth, uint32_t windowsHeight);

    void DestroyGraphicsPipeline(vk::Device device);
    void CreateGraphicsPipeline(vk::Device device, vk::PipelineLayout layout, const vk::PipelineCache cache, vk::VertexInputBindingDescription bindingDescriptions, const std::vector<vk::VertexInputAttributeDescription>&attributeDescriptions);

    void DestroyOffscreenFramebuffer(const vulkan::Device&device);

    PixelInfo ReadPixel(const vulkan::Device&device, const glm::dvec2&mousePos);
    PixelInfo ReadPixel(const vulkan::Device&device, const glm::dvec2&mousePos, vk::Queue graphics, const vulkan::Pool&pool);

    // void Submit(vk::Queue graphics, vk::Semaphore wait, vk::Semaphore &signal);

    void UpdateImageData(vk::Device device, vk::Queue graphics, const vulkan::Pool&pool);
};
#endif