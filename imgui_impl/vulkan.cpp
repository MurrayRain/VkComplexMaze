#include <array>
#include "vulkan.hpp"
#include "../vulkan/pipeline.hpp"
#include "../vulkan/framework.hpp"
// backends/vulkan/glsl_shader.vert, compiled with:
// # glslangValidator -V -x -o glsl_shader.vert.u32 glsl_shader.vert
/*
#version 450 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;
layout(push_constant) uniform uPushConstant { vec2 uScale; vec2 uTranslate; } pc;

out gl_PerVertex { vec4 gl_Position; };
layout(location = 0) out struct { vec4 Color; vec2 UV; } Out;

void main()
{
    Out.Color = aColor;
    Out.UV = aUV;
    gl_Position = vec4(aPos * pc.uScale + pc.uTranslate, 0, 1);
}
*/
static uint32_t __glsl_shader_vert_spv[] ={
    0x07230203,0x00010000,0x00080001,0x0000002e,0x00000000,0x00020011,0x00000001,0x0006000b,
    0x00000001,0x4c534c47,0x6474732e,0x3035342e,0x00000000,0x0003000e,0x00000000,0x00000001,
    0x000a000f,0x00000000,0x00000004,0x6e69616d,0x00000000,0x0000000b,0x0000000f,0x00000015,
    0x0000001b,0x0000001c,0x00030003,0x00000002,0x000001c2,0x00040005,0x00000004,0x6e69616d,
    0x00000000,0x00030005,0x00000009,0x00000000,0x00050006,0x00000009,0x00000000,0x6f6c6f43,
    0x00000072,0x00040006,0x00000009,0x00000001,0x00005655,0x00030005,0x0000000b,0x0074754f,
    0x00040005,0x0000000f,0x6c6f4361,0x0000726f,0x00030005,0x00000015,0x00565561,0x00060005,
    0x00000019,0x505f6c67,0x65567265,0x78657472,0x00000000,0x00060006,0x00000019,0x00000000,
    0x505f6c67,0x7469736f,0x006e6f69,0x00030005,0x0000001b,0x00000000,0x00040005,0x0000001c,
    0x736f5061,0x00000000,0x00060005,0x0000001e,0x73755075,0x6e6f4368,0x6e617473,0x00000074,
    0x00050006,0x0000001e,0x00000000,0x61635375,0x0000656c,0x00060006,0x0000001e,0x00000001,
    0x61725475,0x616c736e,0x00006574,0x00030005,0x00000020,0x00006370,0x00040047,0x0000000b,
    0x0000001e,0x00000000,0x00040047,0x0000000f,0x0000001e,0x00000002,0x00040047,0x00000015,
    0x0000001e,0x00000001,0x00050048,0x00000019,0x00000000,0x0000000b,0x00000000,0x00030047,
    0x00000019,0x00000002,0x00040047,0x0000001c,0x0000001e,0x00000000,0x00050048,0x0000001e,
    0x00000000,0x00000023,0x00000000,0x00050048,0x0000001e,0x00000001,0x00000023,0x00000008,
    0x00030047,0x0000001e,0x00000002,0x00020013,0x00000002,0x00030021,0x00000003,0x00000002,
    0x00030016,0x00000006,0x00000020,0x00040017,0x00000007,0x00000006,0x00000004,0x00040017,
    0x00000008,0x00000006,0x00000002,0x0004001e,0x00000009,0x00000007,0x00000008,0x00040020,
    0x0000000a,0x00000003,0x00000009,0x0004003b,0x0000000a,0x0000000b,0x00000003,0x00040015,
    0x0000000c,0x00000020,0x00000001,0x0004002b,0x0000000c,0x0000000d,0x00000000,0x00040020,
    0x0000000e,0x00000001,0x00000007,0x0004003b,0x0000000e,0x0000000f,0x00000001,0x00040020,
    0x00000011,0x00000003,0x00000007,0x0004002b,0x0000000c,0x00000013,0x00000001,0x00040020,
    0x00000014,0x00000001,0x00000008,0x0004003b,0x00000014,0x00000015,0x00000001,0x00040020,
    0x00000017,0x00000003,0x00000008,0x0003001e,0x00000019,0x00000007,0x00040020,0x0000001a,
    0x00000003,0x00000019,0x0004003b,0x0000001a,0x0000001b,0x00000003,0x0004003b,0x00000014,
    0x0000001c,0x00000001,0x0004001e,0x0000001e,0x00000008,0x00000008,0x00040020,0x0000001f,
    0x00000009,0x0000001e,0x0004003b,0x0000001f,0x00000020,0x00000009,0x00040020,0x00000021,
    0x00000009,0x00000008,0x0004002b,0x00000006,0x00000028,0x00000000,0x0004002b,0x00000006,
    0x00000029,0x3f800000,0x00050036,0x00000002,0x00000004,0x00000000,0x00000003,0x000200f8,
    0x00000005,0x0004003d,0x00000007,0x00000010,0x0000000f,0x00050041,0x00000011,0x00000012,
    0x0000000b,0x0000000d,0x0003003e,0x00000012,0x00000010,0x0004003d,0x00000008,0x00000016,
    0x00000015,0x00050041,0x00000017,0x00000018,0x0000000b,0x00000013,0x0003003e,0x00000018,
    0x00000016,0x0004003d,0x00000008,0x0000001d,0x0000001c,0x00050041,0x00000021,0x00000022,
    0x00000020,0x0000000d,0x0004003d,0x00000008,0x00000023,0x00000022,0x00050085,0x00000008,
    0x00000024,0x0000001d,0x00000023,0x00050041,0x00000021,0x00000025,0x00000020,0x00000013,
    0x0004003d,0x00000008,0x00000026,0x00000025,0x00050081,0x00000008,0x00000027,0x00000024,
    0x00000026,0x00050051,0x00000006,0x0000002a,0x00000027,0x00000000,0x00050051,0x00000006,
    0x0000002b,0x00000027,0x00000001,0x00070050,0x00000007,0x0000002c,0x0000002a,0x0000002b,
    0x00000028,0x00000029,0x00050041,0x00000011,0x0000002d,0x0000001b,0x0000000d,0x0003003e,
    0x0000002d,0x0000002c,0x000100fd,0x00010038
};

// glsl_shader.frag, compiled with:
// # glslangValidator -V -x -o glsl_shader.frag.u32 glsl_shader.frag
/*
#version 450 core
layout(location = 0) out vec4 fColor;
layout(set=0, binding=0) uniform sampler2D sTexture;
layout(location = 0) in struct { vec4 Color; vec2 UV; } In;
void main()
{
    fColor = In.Color * texture(sTexture, In.UV.st);
}
*/
static uint32_t __glsl_shader_frag_spv[] ={
    0x07230203,0x00010000,0x00080001,0x0000001e,0x00000000,0x00020011,0x00000001,0x0006000b,
    0x00000001,0x4c534c47,0x6474732e,0x3035342e,0x00000000,0x0003000e,0x00000000,0x00000001,
    0x0007000f,0x00000004,0x00000004,0x6e69616d,0x00000000,0x00000009,0x0000000d,0x00030010,
    0x00000004,0x00000007,0x00030003,0x00000002,0x000001c2,0x00040005,0x00000004,0x6e69616d,
    0x00000000,0x00040005,0x00000009,0x6c6f4366,0x0000726f,0x00030005,0x0000000b,0x00000000,
    0x00050006,0x0000000b,0x00000000,0x6f6c6f43,0x00000072,0x00040006,0x0000000b,0x00000001,
    0x00005655,0x00030005,0x0000000d,0x00006e49,0x00050005,0x00000016,0x78655473,0x65727574,
    0x00000000,0x00040047,0x00000009,0x0000001e,0x00000000,0x00040047,0x0000000d,0x0000001e,
    0x00000000,0x00040047,0x00000016,0x00000022,0x00000000,0x00040047,0x00000016,0x00000021,
    0x00000000,0x00020013,0x00000002,0x00030021,0x00000003,0x00000002,0x00030016,0x00000006,
    0x00000020,0x00040017,0x00000007,0x00000006,0x00000004,0x00040020,0x00000008,0x00000003,
    0x00000007,0x0004003b,0x00000008,0x00000009,0x00000003,0x00040017,0x0000000a,0x00000006,
    0x00000002,0x0004001e,0x0000000b,0x00000007,0x0000000a,0x00040020,0x0000000c,0x00000001,
    0x0000000b,0x0004003b,0x0000000c,0x0000000d,0x00000001,0x00040015,0x0000000e,0x00000020,
    0x00000001,0x0004002b,0x0000000e,0x0000000f,0x00000000,0x00040020,0x00000010,0x00000001,
    0x00000007,0x00090019,0x00000013,0x00000006,0x00000001,0x00000000,0x00000000,0x00000000,
    0x00000001,0x00000000,0x0003001b,0x00000014,0x00000013,0x00040020,0x00000015,0x00000000,
    0x00000014,0x0004003b,0x00000015,0x00000016,0x00000000,0x0004002b,0x0000000e,0x00000018,
    0x00000001,0x00040020,0x00000019,0x00000001,0x0000000a,0x00050036,0x00000002,0x00000004,
    0x00000000,0x00000003,0x000200f8,0x00000005,0x00050041,0x00000010,0x00000011,0x0000000d,
    0x0000000f,0x0004003d,0x00000007,0x00000012,0x00000011,0x0004003d,0x00000014,0x00000017,
    0x00000016,0x00050041,0x00000019,0x0000001a,0x0000000d,0x00000018,0x0004003d,0x0000000a,
    0x0000001b,0x0000001a,0x00050057,0x00000007,0x0000001c,0x00000017,0x0000001b,0x00050085,
    0x00000007,0x0000001d,0x00000012,0x0000001c,0x0003003e,0x00000009,0x0000001d,0x000100fd,
    0x00010038
};
// sRGB -> 线性空间（精确分段函数）
static inline float ImGuiSrgbToLinear(float s) {
    return (s <= 0.04045f) ? (s / 12.92f) : powf((s + 0.055f) / 1.055f, 2.4f);
}

// 对打包的 ImU32 顶点色做 RGB 线性化，alpha 保持不变
static inline ImU32 ImGuiLinearizeVertexColor(ImU32 packed) {
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(packed);
    c.x = ImGuiSrgbToLinear(c.x);
    c.y = ImGuiSrgbToLinear(c.y);
    c.z = ImGuiSrgbToLinear(c.z);
    // c.w (alpha) 不转换
    return ImGui::ColorConvertFloat4ToU32(c);
}
namespace vulkan{
    void ImGui::CreatePipelineLayout(vk::Device device){
        auto pc = vk::PushConstantRange(vk::ShaderStageFlagBits::eVertex, 0, sizeof(glm::vec2) * 2);
        pipelines.layout = device.createPipelineLayout(vk::PipelineLayoutCreateInfo({}, mSetLayout, pc));
    }
    void ImGui::SetupDescriptorSetLayout(vk::Device device){
        std::array bindings = {
            vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment)
        };
        mSetLayout = device.createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo({}, bindings));
    }
    void ImGui::CreateFontsTexture(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool){
        ImGuiIO& io = ::ImGui::GetIO();

        unsigned char* pixels;
        int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        vulkan::ImageBuilder builder(device, allocator, width, height, vk::ImageUsageFlagBits::eTransferDst|vk::ImageUsageFlagBits::eSampled, vk::Format::eR8G8B8A8Srgb);
        mFont = builder.need_view().build();
        mFont.copy(device, allocator, pixels, 1, graphics, pool);

        io.Fonts->ClearTexData();
    }
    void ImGui::SetupRenderState(vk::CommandBuffer command, ImDrawData *draw_data, uint32_t currentFrame, int fb_width, int fb_height){
        command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipelines.pipeline);
        // Bind Vertex And Index Buffer:
        mRect[currentFrame].bind(command);

        // Setup viewport:
        vk::Viewport viewport = {};
        viewport.maxDepth = 1;
        viewport.width = fb_width;
        viewport.height = fb_height;
        command.setViewport(0, viewport);

        // Setup scale and translation:
        // Our visible imgui space lies from draw_data->DisplayPps (top left) to draw_data->DisplayPos+data_data->DisplaySize (bottom right). DisplayPos is (0,0) for single viewport apps.
        float scale[2];
        scale[0] = 2.0f / draw_data->DisplaySize.x;
        scale[1] = 2.0f / draw_data->DisplaySize.y;
        float translate[2];
        translate[0] = -1.0f - draw_data->DisplayPos.x * scale[0];
        translate[1] = -1.0f - draw_data->DisplayPos.y * scale[1];
        command.pushConstants(pipelines.layout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(glm::vec2), scale);
        command.pushConstants(pipelines.layout, vk::ShaderStageFlagBits::eVertex, sizeof(glm::vec2), sizeof(glm::vec2), translate);
    }
    static uint32_t ImGui_ImplVulkan_MemoryType(vk::PhysicalDevice physicalDevice, vk::MemoryPropertyFlags properties, uint32_t type_bits){
        vk::PhysicalDeviceMemoryProperties prop = physicalDevice.getMemoryProperties();
        for (uint32_t i = 0; i < prop.memoryTypeCount; i++)
            if ((prop.memoryTypes[i].propertyFlags & properties) == properties && type_bits & (1 << i))
                return i;
        return 0xFFFFFFFF; // Unable to find memoryType
    }
    ImGui::ImGui(/* args */){
    }

    ImGui::~ImGui(){
    }

    void ImGui::Cleanup(vk::Device device, vma::Allocator allocator){
        mFont.destroy(device, allocator);
        device.destroySampler(mFontSampler);
        device.destroyPipeline(pipelines.pipeline);
        device.destroyPipelineLayout(pipelines.layout);
        device.destroyDescriptorSetLayout(mSetLayout);
        for (auto&rect:mRect){
            rect.destroy(allocator);
        }
    }

    void ImGui::Setup(vk::Device device, uint32_t imageCount, vk::DescriptorPool pool){
        mRect.resize(imageCount);
        this->imageCount = imageCount;
        mFontSampler = vulkan::framework::CreateTextureSampler(device);
        SetupDescriptorSetLayout(device);
        mSet = device.allocateDescriptorSets(vk::DescriptorSetAllocateInfo(pool, {mSetLayout}))[0];
    }
    
    void ImGui::CreatePipeline(vk::Device device, vk::Format swapchain, vk::Format depth, vk::RenderPass renderPass, vk::PipelineCache cache, vk::SampleCountFlagBits sampleCount){
        CreatePipelineLayout(device);

        vulkan::PipelineBuilder builder(device, pipelines.layout, cache);

        
        auto result = builder.set_render_pass(renderPass)
            .enable_color_blend()
            .set_multi_sample_count(sampleCount)
            .enable_dynamic_rendering(swapchain, depth)
            .add_dynamic_state(vk::DynamicState::eScissor).add_dynamic_state(vk::DynamicState::eViewport)
            .add_vertex_shader(__glsl_shader_vert_spv, sizeof(__glsl_shader_vert_spv))
            .add_fragment_shader(__glsl_shader_frag_spv, sizeof(__glsl_shader_frag_spv))
            .add_vertex_input_binding(0, sizeof(ImDrawVert))
            .add_vert_input_attribute(0, vk::Format::eR32G32Sfloat, IM_OFFSETOF(ImDrawVert, pos))
            .add_vert_input_attribute(1, vk::Format::eR32G32Sfloat, IM_OFFSETOF(ImDrawVert, uv))
            .add_vert_input_attribute(2, vk::Format::eR8G8B8A8Unorm, IM_OFFSETOF(ImDrawVert, col)).build();
        if(result.result == vk::Result::eSuccess){
            pipelines.pipeline = result.value;
        }
        // else{
        //     VK_CHECK_LOG(result.result);
        // }
    }
    void ImGui::CreateFont(vk::Device device, vma::Allocator allocator, const std::string font, vk::Queue graphics, vk::CommandPool pool){
        if(mFont.image != VK_NULL_HANDLE){
            mFont.destroy(device, allocator);
        }

        ImGuiIO&io = ::ImGui::GetIO();
        io.Fonts->Clear();
        io.Fonts->AddFontFromFileTTF(font.c_str(), 20, NULL, io.Fonts->GetGlyphRangesChineseFull());

        CreateFontsTexture(device, allocator, graphics, pool);

        std::vector bindings = {
            vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment)
        };
        vulkan::framework::UpdateDescriptorSets(device, bindings, {}, { mFont }, mSet, mFontSampler);

        // Store our identifier
        io.Fonts->SetTexID((ImTextureID)(VkDescriptorSet)mSet);
    }
    void ImGui::RenderDrawData(vk::CommandBuffer command, vma::Allocator allocator, ImDrawData *draw_data){
        static uint32_t currentFrame;
        // Avoid rendering when minimized, scale coordinates for retina displays (screen coordinates != framebuffer coordinates)
        int fb_width = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
        int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);
        if (fb_width <= 0 || fb_height <= 0)
            return;

        if (draw_data->TotalVtxCount > 0){
            // Create or resize the vertex/index buffers
            size_t vertex_size = draw_data->TotalVtxCount * sizeof(ImDrawVert);
            size_t index_size = draw_data->TotalIdxCount * sizeof(ImDrawIdx);
            auto&rect = mRect[currentFrame];
            if(rect.index == VK_NULL_HANDLE || index_size > rect.index.size){
                allocator.destroyBuffer(rect.index.buffer, rect.index.allocation);
                vulkan::BufferBuilder builder(allocator, index_size, vk::BufferUsageFlagBits::eIndexBuffer);
                rect.index = builder.set_memory_usage(vma::MemoryUsage::eCpuToGpu).build();
            }
            if(rect.vertex == VK_NULL_HANDLE || vertex_size > rect.vertex.size){
                allocator.destroyBuffer(rect.vertex.buffer, rect.vertex.allocation);
                vulkan::BufferBuilder builder(allocator, vertex_size, vk::BufferUsageFlagBits::eVertexBuffer);
                rect.vertex = builder.set_memory_usage(vma::MemoryUsage::eCpuToGpu).build();
            }
            // Upload vertex/index data into a single contiguous GPU buffer
            ImDrawIdx* idx_dst;
            ImDrawVert* vtx_dst;
            allocator.mapMemory(rect.index.allocation, (void **)&idx_dst);
            allocator.mapMemory(rect.vertex.allocation, (void **)&vtx_dst);
            ImDrawVert* vtx_dst_begin = vtx_dst;

            for (int n = 0; n < draw_data->CmdListsCount; n++){
                const ImDrawList* cmd_list = draw_data->CmdLists[n];
                memcpy(vtx_dst, cmd_list->VtxBuffer.Data, cmd_list->VtxBuffer.Size * sizeof(ImDrawVert));
                memcpy(idx_dst, cmd_list->IdxBuffer.Data, cmd_list->IdxBuffer.Size * sizeof(ImDrawIdx));
                vtx_dst += cmd_list->VtxBuffer.Size;
                idx_dst += cmd_list->IdxBuffer.Size;
            }

            // 顶点颜色 sRGB -> Linear
            // 用于抵消 _SRGB 帧缓冲区对片元着色器输出的自动编码，避免双重伽马导致控件发白。
            // 只转换 RGB，保留 alpha。
            for (int i = 0; i < draw_data->TotalVtxCount; i++) {
                vtx_dst_begin[i].col = ImGuiLinearizeVertexColor(vtx_dst_begin[i].col);
            }
            allocator.flushAllocation(rect.index.allocation, 0, VK_WHOLE_SIZE);
            allocator.flushAllocation(rect.vertex.allocation, 0, VK_WHOLE_SIZE);
            allocator.unmapMemory(rect.index.allocation);
            allocator.unmapMemory(rect.vertex.allocation);
        }

        // Setup desired Vulkan state
        SetupRenderState(command, draw_data, currentFrame, fb_width, fb_height);

        // Will project scissor/clipping rectangles into framebuffer space
        ImVec2 clip_off = draw_data->DisplayPos;         // (0,0) unless using multi-viewports
        ImVec2 clip_scale = draw_data->FramebufferScale; // (1,1) unless using retina display which are often (2,2)

        // Render command lists
        // (Because we merged all buffers into a single one, we maintain our own offset into them)
        int global_vtx_offset = 0;
        int global_idx_offset = 0;
        for (int n = 0; n < draw_data->CmdListsCount; n++){
            const ImDrawList* cmd_list = draw_data->CmdLists[n];
            for (int cmd_i = 0; cmd_i < cmd_list->CmdBuffer.Size; cmd_i++){
                const ImDrawCmd* pcmd = &cmd_list->CmdBuffer[cmd_i];
                if (pcmd->UserCallback != NULL){
                    // User callback, registered via ImDrawList::AddCallback()
                    // (ImDrawCallback_ResetRenderState is a special callback value used by the user to request the renderer to reset render state.)
                    if (pcmd->UserCallback == ImDrawCallback_ResetRenderState)
                        SetupRenderState(command, draw_data, currentFrame, fb_width, fb_height);
                    else
                        pcmd->UserCallback(cmd_list, pcmd);
                }
                else{
                    // Project scissor/clipping rectangles into framebuffer space
                    ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x, (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
                    ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x, (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);

                    // Clamp to viewport as vkCmdSetScissor() won't accept values that are off bounds
                    if (clip_min.x < 0.0f) { clip_min.x = 0.0f; }
                    if (clip_min.y < 0.0f) { clip_min.y = 0.0f; }
                    if (clip_max.x > fb_width) { clip_max.x = (float)fb_width; }
                    if (clip_max.y > fb_height) { clip_max.y = (float)fb_height; }
                    if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
                        continue;

                    // Apply scissor/clipping rectangle
                    vk::Rect2D scissor;
                    scissor.offset.x = (int32_t)(clip_min.x);
                    scissor.offset.y = (int32_t)(clip_min.y);
                    scissor.extent.width = (uint32_t)(clip_max.x - clip_min.x);
                    scissor.extent.height = (uint32_t)(clip_max.y - clip_min.y);
                    command.setScissor(0, 1, &scissor);

                    // Bind DescriptorSet with font or user texture
                    vk::DescriptorSet desc_set = (vk::DescriptorSet)(VkDescriptorSet)pcmd->TextureId;
                    if (sizeof(ImTextureID) < sizeof(ImU64)){
                        // We don't support texture switches if ImTextureID hasn't been redefined to be 64-bit. Do a flaky check that other textures haven't been used.
                        IM_ASSERT(pcmd->TextureId == (ImTextureID)(VkDescriptorSet)mSet);
                        desc_set = mSet;
                    }
                    /*
                        使用推送描述符集则不需要每次都创建一个描述符集。
                        只需要图片的view
                    */
                    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipelines.layout, 0, desc_set, {});

                    // Draw
                    command.drawIndexed(pcmd->ElemCount, 1, pcmd->IdxOffset + global_idx_offset, pcmd->VtxOffset + global_vtx_offset, 0);
                }
            }
            global_idx_offset += cmd_list->IdxBuffer.Size;
            global_vtx_offset += cmd_list->VtxBuffer.Size;
        }

        // Note: at this point both vkCmdSetViewport() and vkCmdSetScissor() have been called.
        // Our last values will leak into user/application rendering IF:
        // - Your app uses a pipeline with VK_DYNAMIC_STATE_VIEWPORT or VK_DYNAMIC_STATE_SCISSOR dynamic state
        // - And you forgot to call vkCmdSetViewport() and vkCmdSetScissor() yourself to explicitely set that state.
        // If you use VK_DYNAMIC_STATE_VIEWPORT or VK_DYNAMIC_STATE_SCISSOR you are responsible for setting the values before rendering.
        // In theory we should aim to backup/restore those values but I am not sure this is possible.
        // We perform a call to vkCmdSetScissor() to set back a full viewport which is likely to fix things for 99% users but technically this is not perfect. (See github #4644)
        command.setScissor(0, vk::Rect2D({}, vk::Extent2D((uint32_t)fb_width, (uint32_t)fb_height)));

        currentFrame = (currentFrame + 1) % imageCount;
    }
    // void ImGui::RenderDrawData(vk::CommandBuffer command, vma::Allocator allocator, ImDrawData *draw_data){
    //     static uint32_t currentFrame;
    //     // Avoid rendering when minimized, scale coordinates for retina displays (screen coordinates != framebuffer coordinates)
    //     int fb_width = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
    //     int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);
    //     if (fb_width <= 0 || fb_height <= 0)
    //         return;
    //     if (draw_data->TotalVtxCount > 0){
    //         // Create or resize the vertex/index buffers
    //         size_t vertex_size = draw_data->TotalVtxCount * sizeof(ImDrawVert);
    //         size_t index_size = draw_data->TotalIdxCount * sizeof(ImDrawIdx);
    //         auto&rect = mRect[currentFrame];
    //         if(!rect.IsVaildIndex() || index_size > rect.GetIndexSize())
    //             rect.CreateIndexBuffer(allocator, index_size, true, sizeof(ImDrawIdx) == 2 ? vk::IndexType::eUint16 : vk::IndexType::eUint32);
    //         if(!rect.IsVaildVertex() || vertex_size > rect.GetVertexSize())
    //             rect.CreateVertexBuffer(allocator, vertex_size, 0, true);
    //         // Upload vertex/index data into a single contiguous GPU buffer
    //         ImDrawIdx* idx_dst = (ImDrawIdx*)rect.MapMemoryIndex(allocator);
    //         ImDrawVert* vtx_dst = (ImDrawVert*)rect.MapMemoryVertex(allocator);
    //         for (int n = 0; n < draw_data->CmdListsCount; n++){
    //             const ImDrawList* cmd_list = draw_data->CmdLists[n];
    //             memcpy(vtx_dst, cmd_list->VtxBuffer.Data, cmd_list->VtxBuffer.Size * sizeof(ImDrawVert));
    //             memcpy(idx_dst, cmd_list->IdxBuffer.Data, cmd_list->IdxBuffer.Size * sizeof(ImDrawIdx));
    //             vtx_dst += cmd_list->VtxBuffer.Size;
    //             idx_dst += cmd_list->IdxBuffer.Size;
    //         }
    //         rect.FlushMappedMemoryRanges(allocator);
    //         rect.UnMapMemoryIndex(allocator);
    //         rect.UnMapMemoryVertex(allocator);
    //     }

    //     // Setup desired Vulkan state
    //     SetupRenderState(command, draw_data, currentFrame, fb_width, fb_height);

    //     // Will project scissor/clipping rectangles into framebuffer space
    //     ImVec2 clip_off = draw_data->DisplayPos;         // (0,0) unless using multi-viewports
    //     ImVec2 clip_scale = draw_data->FramebufferScale; // (1,1) unless using retina display which are often (2,2)

    //     // Render command lists
    //     // (Because we merged all buffers into a single one, we maintain our own offset into them)
    //     int global_vtx_offset = 0;
    //     int global_idx_offset = 0;
    //     for (int n = 0; n < draw_data->CmdListsCount; n++){
    //         const ImDrawList* cmd_list = draw_data->CmdLists[n];
    //         for (int cmd_i = 0; cmd_i < cmd_list->CmdBuffer.Size; cmd_i++){
    //             const ImDrawCmd* pcmd = &cmd_list->CmdBuffer[cmd_i];
    //             if (pcmd->UserCallback != NULL){
    //                 // User callback, registered via ImDrawList::AddCallback()
    //                 // (ImDrawCallback_ResetRenderState is a special callback value used by the user to request the renderer to reset render state.)
    //                 if (pcmd->UserCallback == ImDrawCallback_ResetRenderState)
    //                     SetupRenderState(command, draw_data, currentFrame, fb_width, fb_height);
    //                 else
    //                     pcmd->UserCallback(cmd_list, pcmd);
    //             }
    //             else{
    //                 // Project scissor/clipping rectangles into framebuffer space
    //                 ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x, (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
    //                 ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x, (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);

    //                 // Clamp to viewport as vkCmdSetScissor() won't accept values that are off bounds
    //                 if (clip_min.x < 0.0f) { clip_min.x = 0.0f; }
    //                 if (clip_min.y < 0.0f) { clip_min.y = 0.0f; }
    //                 if (clip_max.x > fb_width) { clip_max.x = (float)fb_width; }
    //                 if (clip_max.y > fb_height) { clip_max.y = (float)fb_height; }
    //                 if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
    //                     continue;

    //                 // Apply scissor/clipping rectangle
    //                 vk::Rect2D scissor;
    //                 scissor.offset.x = (int32_t)(clip_min.x);
    //                 scissor.offset.y = (int32_t)(clip_min.y);
    //                 scissor.extent.width = (uint32_t)(clip_max.x - clip_min.x);
    //                 scissor.extent.height = (uint32_t)(clip_max.y - clip_min.y);
    //                 command.setScissor(0, 1, &scissor);

    //                 // Bind DescriptorSet with font or user texture
    //                 VkDescriptorSet desc_set[1] = { (VkDescriptorSet)pcmd->TextureId };
    //                 if (sizeof(ImTextureID) < sizeof(ImU64)){
    //                     // We don't support texture switches if ImTextureID hasn't been redefined to be 64-bit. Do a flaky check that other textures haven't been used.
    //                     IM_ASSERT(pcmd->TextureId == (ImTextureID)(VkDescriptorSet)mSet);
    //                     desc_set[0] = mSet;
    //                 }
    //                 /*
    //                     使用推送描述符集则不需要每次都创建一个描述符集。
    //                     只需要图片的view
    //                 */
    //                 vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines.layout, 0, 1, desc_set, 0, NULL);

    //                 // Draw
    //                 vkCmdDrawIndexed(command, pcmd->ElemCount, 1, pcmd->IdxOffset + global_idx_offset, pcmd->VtxOffset + global_vtx_offset, 0);
    //             }
    //         }
    //         global_idx_offset += cmd_list->IdxBuffer.Size;
    //         global_vtx_offset += cmd_list->VtxBuffer.Size;
    //     }

    //     // Note: at this point both vkCmdSetViewport() and vkCmdSetScissor() have been called.
    //     // Our last values will leak into user/application rendering IF:
    //     // - Your app uses a pipeline with VK_DYNAMIC_STATE_VIEWPORT or VK_DYNAMIC_STATE_SCISSOR dynamic state
    //     // - And you forgot to call vkCmdSetViewport() and vkCmdSetScissor() yourself to explicitely set that state.
    //     // If you use VK_DYNAMIC_STATE_VIEWPORT or VK_DYNAMIC_STATE_SCISSOR you are responsible for setting the values before rendering.
    //     // In theory we should aim to backup/restore those values but I am not sure this is possible.
    //     // We perform a call to vkCmdSetScissor() to set back a full viewport which is likely to fix things for 99% users but technically this is not perfect. (See github #4644)
    //     VkRect2D scissor = { { 0, 0 }, { (uint32_t)fb_width, (uint32_t)fb_height } };
    //     vkCmdSetScissor(command, 0, 1, &scissor);

    //     currentFrame = (currentFrame + 1) % imageCount;
    // }
}