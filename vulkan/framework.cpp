#include "framework.hpp"
const char *cvmx_chip_type_to_string(vk::Result type){
	switch (type) {
	case vk::Result::eSuccess:return "VK_SUCCESS";
	case vk::Result::eNotReady:return "VK_NOT_READY";
	case vk::Result::eTimeout:return "VK_TIMEOUT";
	case vk::Result::eEventSet:return "VK_EVENT_SET";
	case vk::Result::eEventReset:return "VK_EVENT_RESET";
	case vk::Result::eIncomplete:return "VK_INCOMPLETE";
	case vk::Result::eErrorOutOfHostMemory:return "VK_ERROR_OUT_OF_HOST_MEMORY";
	case vk::Result::eErrorOutOfDeviceMemory:return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
	case vk::Result::eErrorInitializationFailed:return "VK_ERROR_INITIALIZATION_FAILED";
	case vk::Result::eErrorDeviceLost:return "VK_ERROR_DEVICE_LOST";
	case vk::Result::eErrorMemoryMapFailed:return "VK_ERROR_MEMORY_MAP_FAILED";
	case vk::Result::eErrorLayerNotPresent:return "VK_ERROR_LAYER_NOT_PRESENT";
	case vk::Result::eErrorExtensionNotPresent:return "VK_ERROR_EXTENSION_NOT_PRESENT";
	case vk::Result::eErrorFeatureNotPresent:return "VK_ERROR_FEATURE_NOT_PRESENT";
	case vk::Result::eErrorIncompatibleDriver:return "VK_ERROR_INCOMPATIBLE_DRIVER";
	case vk::Result::eErrorTooManyObjects:return "VK_ERROR_TOO_MANY_OBJECTS";
	case vk::Result::eErrorFormatNotSupported:return "VK_ERROR_FORMAT_NOT_SUPPORTED";
	case vk::Result::eErrorFragmentedPool:return "VK_ERROR_FRAGMENTED_POOL";
	case vk::Result::eErrorOutOfPoolMemory:return "VK_ERROR_OUT_OF_POOL_MEMORY";
	case vk::Result::eErrorInvalidExternalHandle:return "VK_ERROR_INVALID_EXTERNAL_HANDLE";
	case vk::Result::eErrorFragmentation:return "VK_ERROR_FRAGMENTATION";
	case vk::Result::eErrorInvalidOpaqueCaptureAddress:return "VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS";
	case vk::Result::eErrorSurfaceLostKHR:return "VK_ERROR_SURFACE_LOST_KHR";
	case vk::Result::eErrorNativeWindowInUseKHR:return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
	case vk::Result::eSuboptimalKHR:return "VK_SUBOPTIMAL_KHR";
	case vk::Result::eErrorOutOfDateKHR:return "VK_ERROR_OUT_OF_DATE_KHR";
	case vk::Result::eErrorIncompatibleDisplayKHR:return "VK_ERROR_INCOMPATIBLE_DISPLAY_KHR";
	case vk::Result::eErrorValidationFailedEXT:return "VK_ERROR_VALIDATION_FAILED_EXT";
	case vk::Result::eErrorInvalidShaderNV:return "VK_ERROR_INVALID_SHADER_NV";
	case vk::Result::eErrorInvalidDrmFormatModifierPlaneLayoutEXT:return "VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT";
	case vk::Result::eErrorNotPermittedEXT:return "VK_ERROR_NOT_PERMITTED_EXT";
	default:
		break;
	}
	return "VK_ERROR_UNKNOWN";
}
namespace vulkan{
    namespace framework{
        vk::Sampler CreateTextureSampler(vk::Device device, vk::SamplerAddressMode addressMode, vk::Filter filter){
            return device.createSampler(vk::SamplerCreateInfo({}, filter, filter, vk::SamplerMipmapMode::eLinear, addressMode, addressMode, addressMode, 0, vk::False, 16, vk::False, vk::CompareOp::eAlways));
        }
        vk::CommandBuffer BeginSingleTimeCommands(vk::Device device, const vk::CommandPool&pool){
            auto commands = device.allocateCommandBuffers(vk::CommandBufferAllocateInfo(pool, vk::CommandBufferLevel::ePrimary, 1))[0];
            commands.begin(vk::CommandBufferBeginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));
            return commands;
        }
        void EndSingleTimeCommands(vk::CommandBuffer command, vk::Queue queue, vk::Device device, const vk::CommandPool&pool){
            command.end();
            
            vk::Fence fence = device.createFence(vk::FenceCreateInfo());
            queue.submit(vk::SubmitInfo({}, {}, {command}), fence);

            device.waitForFences(fence, vk::True, UINT64_MAX);
            device.destroyFence(fence);
            
            device.freeCommandBuffers(pool, command);
        }
        void BeginRenderPassForShadow(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents){
            std::vector<vk::ClearValue> clearValues = { vk::ClearDepthStencilValue(1.0f, 0) };
            command.beginRenderPass(vk::RenderPassBeginInfo(renderPass, frame, vk::Rect2D({}, windowSize), clearValues), contents);
        }
        void BeginRenderPass(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents, const vk::ClearColorValue&clear){
            std::vector<vk::ClearValue> clearValues = { clear, vk::ClearDepthStencilValue(1.0f, 0) };
            command.beginRenderPass(vk::RenderPassBeginInfo(renderPass, frame, vk::Rect2D({}, windowSize), clearValues), contents);
        }
        void BeginRenderPassForMSAA(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass, const vk::Extent2D&windowSize, vk::SubpassContents contents, const vk::ClearColorValue&clear){
            std::vector<vk::ClearValue> clearValues = { clear, clear, vk::ClearDepthStencilValue(1.0f, 0) };
            // std::vector<vk::ClearValue> clearValues(3);
            // clearValues[0] = clear;
            // clearValues[1] = clear;
            // clearValues[2] = vk::ClearDepthStencilValue(1.0f, 0);
            command.beginRenderPass(vk::RenderPassBeginInfo(renderPass, frame, vk::Rect2D({}, windowSize), clearValues), contents);
        }
        void BeginRendering(vk::CommandBuffer command, Image &depth, const vk::Extent2D &windowSize, vk::RenderingFlags flags){
            vk::ClearValue clearValues = vk::ClearDepthStencilValue(1.0f, 0);
            depth.set_layout(command, vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::PipelineStageFlagBits::eEarlyFragmentTests, vk::AccessFlagBits::eDepthStencilAttachmentWrite);
            vk::RenderingAttachmentInfo depthAttachment = vk::RenderingAttachmentInfo(depth.view, depth.layout,
                vk::ResolveModeFlagBits::eNone, {}, vk::ImageLayout::eUndefined, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eDontCare, clearValues);
            command.beginRendering(vk::RenderingInfo(flags, vk::Rect2D({}, windowSize), 1, {}, {}, &depthAttachment));
        }
        void BeginRendering(vk::CommandBuffer command, Image &swapchain, Image &depth, const vk::Extent2D &windowSize, const vk::ClearColorValue &clear, vk::RenderingFlags flags){
            std::vector<vk::ClearValue> clearValues = { clear, vk::ClearDepthStencilValue(1.0f, 0) };
            swapchain.set_layout(command, vk::ImageLayout::eColorAttachmentOptimal, vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::AccessFlagBits::eColorAttachmentWrite);
            depth.set_layout(command, vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::PipelineStageFlagBits::eEarlyFragmentTests, vk::AccessFlagBits::eDepthStencilAttachmentWrite);
            // std::vector<vk::RenderingAttachmentInfo>colorAttachment(swapchain.size());//多重渲染目标
            // for(uint32_t i = 0; i < colorAttachment.size(); ++i){
            //     colorAttachment[i].imageView = swapchain[i].view;
            //     colorAttachment[i].imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
            //     colorAttachment[i].loadOp = vk::AttachmentLoadOp::eClear;
            //     colorAttachment[i].storeOp = vk::AttachmentStoreOp::eStore;
            //     colorAttachment[i].clearValue.color = clear;
            // }
            vk::RenderingAttachmentInfo depthAttachment = vk::RenderingAttachmentInfo(depth.view, depth.layout,
                vk::ResolveModeFlagBits::eNone, {}, vk::ImageLayout::eUndefined, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eDontCare, clearValues[1]);
            vk::RenderingAttachmentInfo colorAttachment = vk::RenderingAttachmentInfo(swapchain.view, swapchain.layout,
                vk::ResolveModeFlagBits::eNone, {}, vk::ImageLayout::eUndefined, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eDontCare, clearValues[0]);
            command.beginRendering(vk::RenderingInfo(flags, vk::Rect2D({}, windowSize), 1, {}, colorAttachment, &depthAttachment));
        }
        void BeginRendering(vk::CommandBuffer command, Image &swapchain, Image &multiSampled, Image &depth, const vk::Extent2D &windowSize, const vk::ClearColorValue &clear, vk::RenderingFlags flags){
            std::vector<vk::ClearValue> clearValues = { clear, vk::ClearDepthStencilValue(1.0f, 0) };
            swapchain.set_layout(command, vk::ImageLayout::eColorAttachmentOptimal, vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::AccessFlagBits::eColorAttachmentWrite);
            depth.set_layout(command, vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::PipelineStageFlagBits::eEarlyFragmentTests, vk::AccessFlagBits::eDepthStencilAttachmentWrite);
            multiSampled.set_layout(command, vk::ImageLayout::eColorAttachmentOptimal, vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::AccessFlagBits::eColorAttachmentWrite);
            
            vk::RenderingAttachmentInfo depthAttachment = vk::RenderingAttachmentInfo(depth.view, depth.layout,
                vk::ResolveModeFlagBits::eNone, {}, vk::ImageLayout::eUndefined, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eDontCare, clearValues[1]);
            vk::RenderingAttachmentInfo colorAttachment = vk::RenderingAttachmentInfo(multiSampled.view, multiSampled.layout,
                vk::ResolveModeFlagBits::eAverage, swapchain.view, swapchain.layout, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eDontCare);
            command.beginRendering(vk::RenderingInfo(flags, vk::Rect2D({}, windowSize), 1, {}, colorAttachment, &depthAttachment));
        }
        void EndRendering(vk::CommandBuffer command, Image&swapchain){
            command.endRendering();
            if(swapchain != VK_NULL_HANDLE)swapchain.set_layout(command, vk::ImageLayout::ePresentSrcKHR, vk::PipelineStageFlagBits::eBottomOfPipe, vk::AccessFlagBits::eNone);
            // for (auto&it:color){//多重渲染目标
            //     it->set_layout(command, vk::ImageLayout::ePresentSrcKHR, vk::PipelineStageFlagBits::eBottomOfPipe, vk::AccessFlagBits::eMemoryRead);
            // }
        }
        void SetImageLayout(vk::CommandBuffer command, vk::Image image, vk::ImageLayout layout, vk::ImageLayout newLayout, vk::PipelineStageFlags srcStage, vk::PipelineStageFlags dstStage, vk::AccessFlags srcAccessMask, vk::AccessFlags dstAccessMask, const vk::ImageSubresourceRange&subresourceRange)noexcept{
            vk::ImageMemoryBarrier barrier = {};
            barrier.sType = vk::StructureType::eImageMemoryBarrier;
            barrier.oldLayout = layout;
            barrier.newLayout = newLayout;
            barrier.srcQueueFamilyIndex =  VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image;
            barrier.subresourceRange = subresourceRange;
            barrier.srcAccessMask = srcAccessMask;
            barrier.dstAccessMask = dstAccessMask;

            command.pipelineBarrier(srcStage, dstStage, {},{}, {}, barrier);

            layout = newLayout;
        }
        void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Buffer> &buffer, vk::DescriptorSet &destSet){
            UpdateDescriptorSets(device, bindings, buffer, {}, destSet);
        }
        void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Image> &image, vk::DescriptorSet &destSet, const vk::Sampler &sampler, bool shaderreadonlay){
            UpdateDescriptorSets(device, bindings, {}, image, destSet, sampler, shaderreadonlay);
        }
        void UpdateDescriptorSets(vk::Device device, const std::vector<vk::DescriptorSetLayoutBinding> &bindings, const std::vector<vulkan::Buffer> &buffer, const std::vector<vulkan::Image> &image, vk::DescriptorSet &destSet, const vk::Sampler &sampler, bool shaderreadonly){
            std::array<uint32_t, 2>index = {};//一个uniform一个图片采样器。如果需要其他则个数必须增加
            std::vector<vk::WriteDescriptorSet>writeDescriptorSets;
            std::vector<vk::DescriptorBufferInfo>descriptorBufferInfo(buffer.size());
            std::vector<vk::DescriptorImageInfo>descriptorImageInfo(image.size());
            for (size_t i = 0; i < bindings.size(); ++i){
                vk::WriteDescriptorSet writeDescriptorSet;
                writeDescriptorSet.dstSet = destSet;
                writeDescriptorSet.descriptorCount = 1;
                writeDescriptorSet.dstBinding = bindings[i].binding;
                writeDescriptorSet.descriptorType = bindings[i].descriptorType;
                switch (bindings[i].descriptorType){
                //unlikely表示该分支被执行的概率较低
                [[unlikely]]case vk::DescriptorType::eStorageImage:
                [[unlikely]]case vk::DescriptorType::eInputAttachment:
                //fallthrough表示上一个case没加brak是有意的
                [[likely]]case vk::DescriptorType::eCombinedImageSampler:
                    if(index[1] < image.size()){
                        descriptorImageInfo[index[1]].sampler = sampler;
                        descriptorImageInfo[index[1]].imageView = image[index[1]].view;
                        if(bindings[i].descriptorType == vk::DescriptorType::eStorageImage){
                            descriptorImageInfo[index[1]].imageLayout = vk::ImageLayout::eGeneral;
                        }
                        else{
                            if(shaderreadonly){
                                descriptorImageInfo[index[1]].imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                            }
                            else{
                                descriptorImageInfo[index[1]].imageLayout = image[index[1]].layout;
                            }
                        }
                        writeDescriptorSet.pImageInfo = &descriptorImageInfo[index[1]++];
                        writeDescriptorSets.push_back(writeDescriptorSet);
                    }
                    break;
                [[likely]]case vk::DescriptorType::eUniformBuffer:
                [[unlikely]]case vk::DescriptorType::eStorageBuffer:
                [[likely]]case vk::DescriptorType::eUniformBufferDynamic:
                [[unlikely]]case vk::DescriptorType::eStorageBufferDynamic:
                    if(index[0] < buffer.size()){
                        descriptorBufferInfo[index[0]].offset = 0;
                        descriptorBufferInfo[index[0]].range = buffer[index[0]].size;
                        descriptorBufferInfo[index[0]].buffer = buffer[index[0]].buffer;
                        writeDescriptorSet.pBufferInfo = &descriptorBufferInfo[index[0]++];
                        writeDescriptorSets.push_back(writeDescriptorSet);
                    }
                    break;
                [[unlikely]]default:
                    break;
                }
            }
            device.updateDescriptorSets(writeDescriptorSets.size(), writeDescriptorSets.data(), 0, nullptr);
        }
    }
}