#include "PickingTexture.hpp"
void PickingTexture::DestroyOffscreen(vk::Device device){
    device.destroyRenderPass(offscreenPass.renderPass);
}
void PickingTexture::CreateOffscreenRenderpass(vk::Device device){
    std::array<vk::AttachmentDescription, 2>attachmentDescription{};
    attachmentDescription[0].format = COLOR_FORMAT;
    attachmentDescription[0].samples = vk::SampleCountFlagBits::e1;
    attachmentDescription[0].loadOp = vk::AttachmentLoadOp::eClear;
    attachmentDescription[0].storeOp = vk::AttachmentStoreOp::eStore;						// We will read from depth, so it's important to store the depth attachment results
    attachmentDescription[0].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
    attachmentDescription[0].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
    attachmentDescription[0].initialLayout = vk::ImageLayout::eUndefined;
    attachmentDescription[0].finalLayout = vk::ImageLayout::eShaderReadOnlyOptimal;

    attachmentDescription[1].format = DEPTH_FORMAT;
    attachmentDescription[1].samples = vk::SampleCountFlagBits::e1;
    attachmentDescription[1].loadOp = vk::AttachmentLoadOp::eClear;
    attachmentDescription[1].storeOp = vk::AttachmentStoreOp::eStore;
    attachmentDescription[1].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
    attachmentDescription[1].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
    attachmentDescription[1].initialLayout = vk::ImageLayout::eUndefined;
    attachmentDescription[1].finalLayout = vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal;

    vk::AttachmentReference attachmentReference = {};
    // attachmentReference.attachment = 0;
    attachmentReference.layout = vk::ImageLayout::eColorAttachmentOptimal;
    vk::AttachmentReference depthReference = {};
    depthReference.attachment = 1;
    depthReference.layout = vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal;

    vk::SubpassDescription subpass = {};
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &attachmentReference;
    subpass.pDepthStencilAttachment = &depthReference;
    subpass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;

    // Use subpass dependencies for layout transitions
    std::array<vk::SubpassDependency, 2> dependencies;
    dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[0].dstSubpass = 0;
    dependencies[0].srcStageMask = vk::PipelineStageFlagBits::eBottomOfPipe;
    dependencies[0].dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    dependencies[0].srcAccessMask = vk::AccessFlagBits::eMemoryRead;
    dependencies[0].dstAccessMask = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
    dependencies[0].dependencyFlags = vk::DependencyFlagBits::eByRegion;

    dependencies[1].srcSubpass = 0;
    dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[1].srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    dependencies[1].dstStageMask = vk::PipelineStageFlagBits::eBottomOfPipe;
    dependencies[1].srcAccessMask = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
    dependencies[1].dstAccessMask = vk::AccessFlagBits::eMemoryRead;
    dependencies[1].dependencyFlags = vk::DependencyFlagBits::eByRegion;

    vk::RenderPassCreateInfo renderPassCreateInfo = {};
    renderPassCreateInfo.sType = vk::StructureType::eRenderPassCreateInfo;
    renderPassCreateInfo.subpassCount = 1;
    renderPassCreateInfo.pSubpasses = &subpass;
    renderPassCreateInfo.pDependencies = dependencies.data();
    renderPassCreateInfo.pAttachments = attachmentDescription.data();
    renderPassCreateInfo.attachmentCount = attachmentDescription.size();
    renderPassCreateInfo.dependencyCount = static_cast<uint32_t>(dependencies.size());

    offscreenPass.renderPass = device.createRenderPass(renderPassCreateInfo);
}
void PickingTexture::CreateOffscreen(const vulkan::Device&device, uint32_t windowWidth, uint32_t windowHeight){
    offscreenPass.width = windowWidth;
    offscreenPass.height = windowHeight;
    vk::Extent3D size;
    size.depth = 1;
    size.width = offscreenPass.width;
    size.height = offscreenPass.height;
    offscreenPass.color.Create(device, size, vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eSampled, COLOR_FORMAT);// We will sample directly from the color attachment for the shadow mapping
    offscreenPass.color.CreateView(device);
    offscreenPass.depth.SetAspectMask(vk::ImageAspectFlagBits::eDepth|vk::ImageAspectFlagBits::eStencil);
    offscreenPass.depth.Create(device, size, vk::ImageUsageFlagBits::eDepthStencilAttachment, DEPTH_FORMAT);
    offscreenPass.depth.CreateView(device);
    if(!device.IsEnableDynamicRendering()){
        CreateOffscreenRenderpass(device);
        vk::Device dev = device;
        std::array<VkImageView, 2>attachment = { offscreenPass.color.GetView(), offscreenPass.depth.GetView() };
        VkFramebufferCreateInfo frameBufferInfo = {};
        frameBufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        frameBufferInfo.layers = 1;
        frameBufferInfo.width = offscreenPass.width;
        frameBufferInfo.height = offscreenPass.height;
        frameBufferInfo.renderPass = offscreenPass.renderPass;
        frameBufferInfo.pAttachments = attachment.data();
        frameBufferInfo.attachmentCount = attachment.size();
        offscreenPass.frameBuffer = dev.createFramebuffer(frameBufferInfo);
    }
}
PickingTexture::PickingTexture(){
}

PickingTexture::~PickingTexture(){
}

void PickingTexture::Cleanup(const vulkan::Device&device){
    vk::Device dev = device;
    mIntermediateImage.Destroy(device);
    DestroyOffscreenFramebuffer(device);
    dev.destroySemaphore(offscreenPass.semaphore);
    
    DestroyGraphicsPipeline(device);
}
void PickingTexture::Setup(const vulkan::Device&device, const vulkan::Pool&pool, uint32_t scissorWidth, uint32_t scissorHeight){
    vk::Device dev = device;
    enableDymanicRendering = device.IsEnableDynamicRendering();
    CreateOffscreen(device, scissorWidth, scissorHeight);

    vk::Extent3D size = offscreenPass.color.GetSize();
    mIntermediateImage.SetSize(size);
    mIntermediateImage.SetPixelSize(4 * 4);
    mIntermediateImage.SetFormt(COLOR_FORMAT);
    mIntermediateImage.Settiling(vk::ImageTiling::eLinear);
    mIntermediateImage.Create(device, vk::ImageUsageFlagBits::eTransferDst|vk::ImageUsageFlagBits::eSampled);
    mIntermediateImage.CreateView(device);

    vk::SemaphoreCreateInfo semaphoreCreateInfo = {};
    semaphoreCreateInfo.sType = vk::StructureType::eSemaphoreCreateInfo;
    offscreenPass.semaphore = dev.createSemaphore(semaphoreCreateInfo);

    mCommand = pool.AllocateCommandBuffers(device);
}

void PickingTexture::RecordCommand(void(*Draw)(vk::CommandBuffer, const vk::Pipeline *, uint32_t)){
    vulkan::framework::BeginCommands(mCommand, vk::CommandBufferUsageFlagBits::eSimultaneousUse);
    DrawToOffscreen(mCommand, Draw);
    vkEndCommandBuffer(mCommand);
}
void PickingTexture::DrawToOffscreen(vk::CommandBuffer command, void (*Draw)(vk::CommandBuffer, const vk::Pipeline *, uint32_t)){
    if(enableDymanicRendering){
        vulkan::framework::BeginRendering(command, {&offscreenPass.color}, offscreenPass.depth, {offscreenPass.width, offscreenPass.height});
    }
    else{
        vulkan::framework::BeginRenderPass(command, offscreenPass.frameBuffer, offscreenPass.renderPass, {offscreenPass.width, offscreenPass.height});
    }
    vk::Pipeline pipeline = offscreen;
    Draw(command, &pipeline, 1);
    if(enableDymanicRendering){
        vulkan::framework::EndRendering(command, offscreenPass.color);
    }
    else{
        vkCmdEndRenderPass(command);
    }
}
void PickingTexture::DestroyGraphicsPipeline(vk::Device device){
    // pipelines.debug.DestroyLayout(device);
    // pipelines.debug.DestroyPipeline(device);

    // device.destroyPipeline(pipelines.offscreen);
    offscreen.Destroy(device);
}
void PickingTexture::CreateGraphicsPipeline(vk::Device device, vk::PipelineLayout layout, const vk::PipelineCache cache, vk::VertexInputBindingDescription bindingDescriptions, const std::vector<vk::VertexInputAttributeDescription>&attributeDescriptions){
    offscreen.EnableDepthTest();
    offscreen.PushColorBlendAttachmentState();
    offscreen.SetRenderPass(offscreenPass.renderPass);
    offscreen.PushColorFormat(offscreenPass.color.GetFormat());
    offscreen.SetDepthFormat(offscreenPass.depth.GetFormat());
    offscreen.PushShaders(device, vk::ShaderStageFlagBits::eVertex, "shaders/base.vert.spv");
    offscreen.PushShaders(device, vk::ShaderStageFlagBits::eFragment, "shaders/offscreen.frag.spv");
    offscreen.PushVertexInputBindingDescription(bindingDescriptions.binding, bindingDescriptions.stride);
    for (auto&it:attributeDescriptions){
        offscreen.PushVertInputAttributeDescription(it.location, it.format, it.offset, it.binding);
    }
    offscreen.Create(device, layout, cache);
}
void PickingTexture::DestroyOffscreenFramebuffer(const vulkan::Device&device){
    vk::Device dev = device;
    DestroyOffscreen(device);
    offscreenPass.color.Destroy(device);
    offscreenPass.depth.Destroy(device);
    dev.destroyFramebuffer(offscreenPass.frameBuffer);
}

PixelInfo PickingTexture::ReadPixel(const vulkan::Device&device, const glm::dvec2&mousePos){
    PixelInfo info;
    vma::Allocator allocator = device.GetAllocator();
    const char* data = (const char *)allocator.mapMemory(mIntermediateImage.GetMemory());
    data += subResourceLayout.offset;
    // If source is BGR (destination is always RGB) and we can't use blit (which does automatic conversion), we'll have to manually swizzle color components
    // ppm binary pixel data
    //目前没看出问题...或许算是完成了
    for (double y = 0; y < offscreenPass.height; ++y){
        glm::float32_t *pixel = (glm::float32_t*)data;
        for (double x = 0; x < offscreenPass.width; ++x){
            if(std::abs(x - mousePos.x) < 1 && std::abs(y - mousePos.y) < 1){
                memcpy(&info, pixel, sizeof(PixelInfo));
                y = offscreenPass.height;
                break;
            }
            pixel += 4;
        }
        data += subResourceLayout.rowPitch;
    }
    allocator.unmapMemory(mIntermediateImage.GetMemory());
    return info;
}
PixelInfo PickingTexture::ReadPixel(const vulkan::Device&device, const glm::dvec2&mousePos, vk::Queue graphics, const vulkan::Pool&pool){
    UpdateImageData(device, graphics, pool);
    return ReadPixel(device, mousePos);
}
// void PickingTexture::Submit(vk::Queue graphics, vk::Semaphore wait, vk::Semaphore &signal){
//     signal = offscreenPass.semaphore;
//     vulkan::framework::Submit(mCommand, graphics, wait, offscreenPass.semaphore);
// }

void PickingTexture::UpdateImageData(vk::Device device, vk::Queue graphics, const vulkan::Pool&pool){
    vk::ImageSubresource subResource { mIntermediateImage.GetAspectMask(), 0, 0 };
    device.getImageSubresourceLayout(mIntermediateImage.GetImage(), &subResource, &subResourceLayout);
    vk::CommandBuffer command = vulkan::framework::BeginSingleTimeCommands(device, pool);
    mIntermediateImage.Copy(command, offscreenPass.color);
    vulkan::framework::EndSingleTimeCommands(command, graphics, device, pool);
}
