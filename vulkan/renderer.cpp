#include "renderer.hpp"
namespace vulkan{
    void Synchronize::Destroy(vk::Device device){
        device.destroyFence(fences);
        device.destroySemaphore(imageAcquired);
        device.destroySemaphore(renderComplete);
    }
    void Synchronize::Create(vk::Device device){
        fences = device.createFence(vk::FenceCreateInfo(vk::FenceCreateFlagBits::eSignaled));
        imageAcquired = device.createSemaphore(vk::SemaphoreCreateInfo());
        renderComplete = device.createSemaphore(vk::SemaphoreCreateInfo());
    }
    void Renderer::Cleanup(vk::Device device, vma::Allocator allocator){
        DestroySynchronize(device);
        DestroyFrameBuffer(device);
        depthStencil.destroy(device, allocator);
        multiSampled.destroy(device, allocator);

        auto swapchain_image_views = mSwapchain.get_image_views().value();
        mSwapchain.destroy_image_views(swapchain_image_views);
        vkb::destroy_swapchain(mSwapchain);
        device.destroyRenderPass(renderPass);
        for (auto&pool:commandPool){
            device.destroyCommandPool(pool);
        }   
    }
    void Renderer::CreateDepthImage(vk::Device device, vma::Allocator allocator){
        vulkan::ImageBuilder builder(device, allocator, mSwapchain.extent.width, mSwapchain.extent.height, vk::ImageUsageFlagBits::eDepthStencilAttachment, DEPTH_FORMAT);
        depthStencil = builder.set_aspect_mask(vk::ImageAspectFlagBits::eDepth|vk::ImageAspectFlagBits::eStencil).set_sample_count(sampleCount).need_view().build();
    }
    void Renderer::CreateFrameBuffer(vk::Device device){
        framebuffers.resize(mSwapchain.image_count);
        auto imageView = mSwapchain.get_image_views().value();
        std::array<vk::ImageView, 2> frameBufferAttachments = { imageView[0], depthStencil.view };

        vk::FramebufferCreateInfo info = {};
        info.layers = 1;
        info.renderPass = renderPass;
        info.width = mSwapchain.extent.width;
        info.height = mSwapchain.extent.height;
        info.pAttachments = frameBufferAttachments.data();
        info.attachmentCount = frameBufferAttachments.size();
        for (size_t i = 0; i < framebuffers.size(); ++i){
            frameBufferAttachments[0] = imageView[i];
            framebuffers[i] = device.createFramebuffer(info);
        }
    }
    void Renderer::CreateFrameBufferForMsaa(vk::Device device){
        framebuffers.resize(mSwapchain.image_count);
        auto imageView = mSwapchain.get_image_views().value();
        std::array<vk::ImageView, 3> frameBufferAttachments = { multiSampled.view, imageView[0], depthStencil.view };

        vk::FramebufferCreateInfo info = {};
        info.layers = 1;
        info.renderPass = renderPass;
        info.width = mSwapchain.extent.width;
        info.height = mSwapchain.extent.height;
        info.pAttachments = frameBufferAttachments.data();
        info.attachmentCount = frameBufferAttachments.size();
        for (size_t i = 0; i < framebuffers.size(); ++i){
            frameBufferAttachments[1] = imageView[i];
            framebuffers[i] = device.createFramebuffer(info);
        }
    }
    void vulkan::Renderer::CreateMultiSampledImage(vk::Device device, vma::Allocator allocator){
        vulkan::ImageBuilder builder(device, allocator, mSwapchain.extent.width, mSwapchain.extent.height, vk::ImageUsageFlagBits::eColorAttachment|vk::ImageUsageFlagBits::eTransientAttachment, (vk::Format)mSwapchain.image_format);
        multiSampled = builder.set_sample_count(sampleCount).need_view().build();
    }
    void Renderer::CreateSynchronize(vk::Device device){
        synchronize.resize(mSwapchain.image_count);
        for (auto&it:synchronize){
            it.Create(device);
        }
    }
    void Renderer::DestroyFrameBuffer(vk::Device device){
        for (auto&it:framebuffers){
            device.destroyFramebuffer(it);
        }
    }
    void Renderer::DestroySynchronize(vk::Device device){
        for (auto&it:synchronize){
            it.Destroy(device);
        }
    }
    void Renderer::CreateRenderPass(vk::Device device){
        std::array<vk::SubpassDependency, 1> dependency = {};
        dependency[0].setDstSubpass(0);
        dependency[0].setSrcSubpass(VK_SUBPASS_EXTERNAL);
        dependency[0].setSrcAccessMask(vk::AccessFlagBits::eNoneKHR);
        dependency[0].setSrcStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
        dependency[0].setDstStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
        dependency[0].setDstAccessMask(vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite);

        vk::AttachmentReference colorAttachmentRef;
        vk::AttachmentReference depthAttachmentRef;
        colorAttachmentRef.attachment = 0;//framebuffer中第一个imageview
        colorAttachmentRef.layout = vk::ImageLayout::eColorAttachmentOptimal;
        depthAttachmentRef.attachment = 1;//framebuffer中第二个imageview
        depthAttachmentRef.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
        
        std::array<vk::SubpassDescription, 1>subPass = {};
        subPass[0].colorAttachmentCount = 1;
        subPass[0].pColorAttachments = &colorAttachmentRef;
        subPass[0].pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
        subPass[0].pDepthStencilAttachment = &depthAttachmentRef;
        // subPass[0].pInputAttachments = VK_NULL_HANDLE;//被着色器读取的附着
        // subPass[0].pResolveAttachments =  VK_NULL_HANDLE;//用于多重采样的颜色附着
        // subPass[0].pPreserveAttachments = VK_NULL_HANDLE;//保留的附着, 用于在子流程之间传递数据
        
        std::array<vk::AttachmentDescription, 2>attachmentDescription = {};
        attachmentDescription[0].format = (vk::Format)mSwapchain.image_format;
        attachmentDescription[0].samples = vk::SampleCountFlagBits::e1;
        attachmentDescription[0].loadOp = vk::AttachmentLoadOp::eClear;
        attachmentDescription[0].storeOp = vk::AttachmentStoreOp::eStore;
        // attachmentDescription[0].initialLayout = vk::ImageLayout::eUndefined;
        attachmentDescription[0].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        attachmentDescription[0].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        attachmentDescription[0].finalLayout = vk::ImageLayout::ePresentSrcKHR;

        attachmentDescription[1].format = DEPTH_FORMAT;
        attachmentDescription[1].samples = vk::SampleCountFlagBits::e1;
        attachmentDescription[1].loadOp = vk::AttachmentLoadOp::eClear;
        // attachmentDescription[1].initialLayout = vk::ImageLayout::eUndefined;
        attachmentDescription[1].storeOp = vk::AttachmentStoreOp::eDontCare;
        attachmentDescription[1].stencilLoadOp = vk::AttachmentLoadOp::eClear;
        attachmentDescription[1].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        attachmentDescription[1].finalLayout = depthAttachmentRef.layout;
        
        vk::RenderPassCreateInfo info = {};
        info.pSubpasses = subPass.data();
        info.subpassCount = subPass.size();
        info.pDependencies = dependency.data();
        info.dependencyCount = dependency.size();
        info.pAttachments = attachmentDescription.data();
        info.attachmentCount = attachmentDescription.size();
        renderPass = device.createRenderPass(info);
    }
    void Renderer::CreateRenderPassForMsaa(vk::Device device){
        vk::AttachmentReference colorReference = {};
        colorReference.attachment = 0;
        colorReference.layout = vk::ImageLayout::eColorAttachmentOptimal;

        vk::AttachmentReference depthReference = {};
        depthReference.attachment = 2;
        depthReference.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal;

        // Resolve attachment reference for the color attachment
        vk::AttachmentReference resolveReference = {};
        resolveReference.attachment = 1;
        resolveReference.layout = vk::ImageLayout::eColorAttachmentOptimal;
        
        vk::SubpassDescription subpass = {};
        subpass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorReference;
        // Pass our resolve attachments to the sub pass
        subpass.pResolveAttachments = &resolveReference;
        subpass.pDepthStencilAttachment = &depthReference;
        
        std::array<vk::SubpassDependency, 2> dependencies{};

        // Depth attachment
        dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
        dependencies[0].dstSubpass = 0;
        dependencies[0].srcStageMask = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests;
        dependencies[0].dstStageMask = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests;
        dependencies[0].srcAccessMask = vk::AccessFlagBits::eDepthStencilAttachmentWrite;
        dependencies[0].dstAccessMask = vk::AccessFlagBits::eDepthStencilAttachmentWrite | vk::AccessFlagBits::eDepthStencilAttachmentRead;
        // dependencies[0].dependencyFlags = 0;
        // Color attachment
        dependencies[1].srcSubpass = VK_SUBPASS_EXTERNAL;
        dependencies[1].dstSubpass = 0;
        dependencies[1].srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        dependencies[1].dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        // dependencies[1].srcAccessMask = 0;
        dependencies[1].dstAccessMask = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
        // dependencies[1].dependencyFlags = 0;
        // dependencies[0].pInputAttachments = VK_NULL_HANDLE;//被着色器读取的附着
        // dependencies[0].pResolveAttachments =  VK_NULL_HANDLE;//用于多重采样的颜色附着
        // dependencies[0].pPreserveAttachments = VK_NULL_HANDLE;//保留的附着, 用于在子流程之间传递数据
        
        std::array<vk::AttachmentDescription, 3> attachments = {};

        // Multisampled attachment that we render to
        attachments[0].format = (vk::Format)mSwapchain.image_format;
        attachments[0].samples = sampleCount;
        attachments[0].loadOp = vk::AttachmentLoadOp::eClear;
        attachments[0].storeOp = vk::AttachmentStoreOp::eDontCare;
        attachments[0].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        attachments[0].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        attachments[0].initialLayout = vk::ImageLayout::eUndefined;
        attachments[0].finalLayout = vk::ImageLayout::eColorAttachmentOptimal;

        // This is the frame buffer attachment to where the multisampled image
        // will be resolved to and which will be presented to the swapchain
        attachments[1].format = (vk::Format)mSwapchain.image_format;
        attachments[1].samples = vk::SampleCountFlagBits::e1;
        attachments[1].loadOp = vk::AttachmentLoadOp::eDontCare;
        attachments[1].storeOp = vk::AttachmentStoreOp::eStore;
        attachments[1].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        attachments[1].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        attachments[1].initialLayout = vk::ImageLayout::eUndefined;
        attachments[1].finalLayout = vk::ImageLayout::ePresentSrcKHR;

        // Multisampled depth attachment we render to
        attachments[2].format = DEPTH_FORMAT;
        attachments[2].samples = sampleCount;
        attachments[2].loadOp = vk::AttachmentLoadOp::eClear;
        attachments[2].storeOp = vk::AttachmentStoreOp::eDontCare;
        attachments[2].stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        attachments[2].stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        attachments[2].initialLayout = vk::ImageLayout::eUndefined;
        attachments[2].finalLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
        
        vk::RenderPassCreateInfo info = {};
        info.sType = vk::StructureType::eRenderPassCreateInfo;
        info.subpassCount = 1;
        info.pSubpasses = &subpass;
        info.pAttachments = attachments.data();
        info.attachmentCount = attachments.size();
        info.pDependencies = dependencies.data();
        info.dependencyCount = dependencies.size();
        renderPass = device.createRenderPass(info);
    }
    void Renderer::Rendering(vk::Device device, const Queue &vulkanQueue, void (*recordCommand)(vk::CommandBuffer, vulkan::Image&, vulkan::Image&, vulkan::Image &), void (*recreateSwapchain)(void *userData), void *userData){
        executeFrame(device, vulkanQueue,
            [&](vk::CommandBuffer cmd, uint32_t imageIndex) {
                recordCommand(cmd, swapchainImages[imageIndex], multiSampled, depthStencil);
            },
            recreateSwapchain, userData);
    }
    void Renderer::Render(vk::Device device, const Queue &vulkanQueue, void (*recordCommand)(vk::CommandBuffer, vk::Framebuffer, vk::RenderPass), void (*recreateSwapchain)(void *userData), void *userData){
        executeFrame(device, vulkanQueue,
            [&](vk::CommandBuffer cmd, uint32_t /*imageIndex*/) {
                recordCommand(cmd, framebuffers[currentFrame], renderPass);
            },
            recreateSwapchain, userData);
    }
    bool Renderer::RecreateSwapchain(const vkb::Device&device, vma::Allocator allocator, const vk::Extent2D&windowSzie){
        //想不调用vkDeviceWaitIdle重建交换链也行, 在重新创建交换链时, VkSwapchainCreateInfoKHR的结构体中oldSwapChain设置为原来的交换链
        auto ret = vkb::SwapchainBuilder{ device }
            .set_old_swapchain(mSwapchain)
            .set_desired_extent(windowSzie.width, windowSzie.height)
            .build();
        if (!ret) {
            mSwapchain.swapchain = VK_NULL_HANDLE;
            return false;
        }
        vkb::destroy_swapchain(mSwapchain);
        mSwapchain = ret.value();
 
        CreateDepthImage(device.device, allocator);
        if(sampleCount > vk::SampleCountFlagBits::e1)CreateMultiSampledImage(device.device, allocator);
        if(renderPass != VK_NULL_HANDLE){
            DestroyFrameBuffer(device.device);
            if(sampleCount > vk::SampleCountFlagBits::e1){
                CreateFrameBufferForMsaa(device.device);
            }
            else{
                CreateFrameBuffer(device.device);
            }
        }
        return true;
    }
    void Renderer::Setup(const vkb::Device&device, vma::Allocator allocator, const vk::Extent2D&windowSzie, vk::CommandPool pool){
        vkb::SwapchainBuilder swapchain_builder{ device };
        auto swap_ret = swapchain_builder
            .set_desired_format({VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR})
            .set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR)
            .set_desired_extent(windowSzie.width, windowSzie.height)
            .build();
        mSwapchain = swap_ret.value();
        CreateDepthImage(device.device, allocator);
        if(sampleCount > vk::SampleCountFlagBits::e1)CreateMultiSampledImage(device.device, allocator);
        if(device.physical_device.is_extension_present(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)){
            auto images = mSwapchain.get_images().value();
            auto image_views = mSwapchain.get_image_views().value();
            swapchainImages.resize(mSwapchain.image_count);
            for (size_t i = 0; i < mSwapchain.image_count; i++){
                swapchainImages[i].mipLevels = 1;
                swapchainImages[i].arrayLayer = 1;
                swapchainImages[i].image = images[i];
                swapchainImages[i].view = image_views[i];
                swapchainImages[i].aspectMask = vk::ImageAspectFlagBits::eColor;
            }
        }
        else{
            if(sampleCount > vk::SampleCountFlagBits::e1){
                CreateRenderPassForMsaa(device.device);
                CreateFrameBufferForMsaa(device.device);
            }
            else{
                CreateRenderPass(device.device);
                CreateFrameBuffer(device.device);
            }
        }
        CreateSynchronize(device.device);

        vk::Device dev = device.device;
        commandBuffers = dev.allocateCommandBuffers(vk::CommandBufferAllocateInfo(pool, vk::CommandBufferLevel::ePrimary, mSwapchain.image_count));
    }
    void Renderer::SetThreadFun(const vkb::Device&device, void (*threadFun)(vk::CommandBuffer, vk::Format, vk::Format, uint32_t), uint32_t threadCount) noexcept{
        if(threadCount > 0){
            this->threadCount = threadCount;
            this->RenderingThreadFun = threadFun;
            commandPool.resize(threadCount);
            secondaryCommandBuffers.resize(threadCount);
            vk::Device dev = device.device;
            const uint32_t queueFamilyIndex = device.get_queue_index(vkb::QueueType::graphics).value();
            for (size_t i = 0; i < threadCount; i++){
                commandPool[i] = dev.createCommandPool(vk::CommandPoolCreateInfo(vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer, queueFamilyIndex));
                secondaryCommandBuffers[i] = dev.allocateCommandBuffers(vk::CommandBufferAllocateInfo(commandPool[i], vk::CommandBufferLevel::eSecondary, 1))[0];
            }
        }
    }
    void Renderer::SetThreadFun(const vkb::Device&device, void (*threadFun)(vk::CommandBuffer, vk::Framebuffer, vk::RenderPass, uint32_t), uint32_t threadCount) noexcept{
        if(threadCount > 0){
            this->threadCount = threadCount;
            this->RenderThreadFun = threadFun;
            commandPool.resize(threadCount);
            secondaryCommandBuffers.resize(mSwapchain.image_count);
            vk::Device dev = device.device;
            const uint32_t queueFamilyIndex = device.get_queue_index(vkb::QueueType::graphics).value();
            for (size_t i = 0; i < threadCount; i++){
                commandPool[i] = dev.createCommandPool(vk::CommandPoolCreateInfo(vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer, queueFamilyIndex));
                secondaryCommandBuffers[i] = dev.allocateCommandBuffers(vk::CommandBufferAllocateInfo(commandPool[i], vk::CommandBufferLevel::eSecondary, 1))[0];
            }
        }
    }
}