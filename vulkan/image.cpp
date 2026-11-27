#include "image.hpp"
#include "framework.hpp"
namespace vulkan{
    ImageBuilder::ImageBuilder(vk::Device device, vma::Allocator allocator, const vk::Extent3D&size, vk::ImageUsageFlags usage, vk::Format format){
        this->size = size;
        this->usage = usage;
        this->format = format;
        this->device = device;
        this->allocator = allocator;
    }
    ImageBuilder::ImageBuilder(vk::Device device, vma::Allocator allocator, uint32_t width, uint32_t height, vk::ImageUsageFlags usage, vk::Format format){
        size.depth = 1;
        size.width = width;
        size.height = height;

        this->usage = usage;
        this->format = format;
        this->device = device;
        this->allocator = allocator;
    }
    ImageBuilder::~ImageBuilder(){
    }
    Image ImageBuilder::build(){
        Image image = {};
        image.size = size;
        image.format = format;
        image.pixelSize = pixelSize;
        image.mipLevels = mipLevels;
        image.arrayLayer = arrayLayer;
        image.aspectMask = aspectMask;
        vma::AllocationInfo allocationInfo;
        std::tie(image.allocation, image.image) = allocator.createImage(vk::ImageCreateInfo(flags, imageType, format, size, mipLevels, arrayLayer, samplesCount, tiling, usage, vk::SharingMode::eExclusive), vma::AllocationCreateInfo({}, memoryUsage), allocationInfo);
        if(needView){
            image.view = device.createImageView(vk::ImageViewCreateInfo(viewFlags, image.image, viewType, format, {}, vk::ImageSubresourceRange(aspectMask, 0, mipLevels, 0, arrayLayer)));
        }
        return image;
    }
    // vkb::Result<vk::ImageView> ImageBuilder::build_view(vk::Device device, vk::Image image){
    //     return vkb::Result<vk::ImageView>(device.createImageView(vk::ImageViewCreateInfo(viewFlags, image, viewType, format, {}, vk::ImageSubresourceRange(aspectMask, 0, mipLevels, 0, arrayLayer))));
    // }
    vk::CommandBuffer Image::BeginSingleTimeCommands(vk::Device device, vk::CommandPool pool){
        return vulkan::framework::BeginSingleTimeCommands(device, pool);
    }
    void Image::EndSingleTimeCommands(vk::CommandBuffer command, vk::Queue queue, vk::Device device, vk::CommandPool pool){
        vulkan::framework::EndSingleTimeCommands(command, queue, device, pool);
    }
    vk::ImageLayout Image::copy(vk::CommandBuffer command, const Buffer& srcBuffer, uint32_t imageCount, vk::ImageLayout dstLayout, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess){
        const uint32_t imageSize = size.width * size.height * size.depth * pixelSize;
        set_layout(command, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits::eTransfer, vk::AccessFlagBits::eTransferWrite);
        std::vector<vk::BufferImageCopy> bufferCopyRegions(imageCount);
        for (size_t i = 0; i < imageCount; ++i) {
            bufferCopyRegions[i].imageExtent = size;
            bufferCopyRegions[i].bufferOffset = imageSize * i;
            bufferCopyRegions[i].imageSubresource.layerCount = 1;
            bufferCopyRegions[i].imageSubresource.baseArrayLayer = i;
            bufferCopyRegions[i].imageSubresource.aspectMask = aspectMask;
        }
        command.copyBufferToImage(srcBuffer.buffer, image, vk::ImageLayout::eTransferDstOptimal, bufferCopyRegions);

        command.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, dstStage, {},{}, {},
            vk::ImageMemoryBarrier(vk::AccessFlagBits::eTransferWrite, dstAccess, layout, dstLayout, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, image,
            vk::ImageSubresourceRange(aspectMask, 0, mipLevels, 0, arrayLayer))
        );
        return dstLayout;
    }
    void Image::copy(vk::CommandBuffer command, Image&src) {
        assert(format == src.format);
        assert(mipLevels == src.mipLevels);
        assert(size.width == src.size.width && size.height== src.size.height && size.depth == src.size.depth);

        const uint32_t layerCount = arrayLayer;
        src.set_layout(command, vk::ImageLayout::eTransferSrcOptimal, vk::PipelineStageFlagBits::eTransfer, vk::AccessFlagBits::eTransferRead);
        set_layout(command, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits::eTransfer, vk::AccessFlagBits::eTransferWrite);

        std::vector<vk::ImageCopy> regions(mipLevels);
        for (uint32_t i = 0; i < mipLevels; ++i) {
            vk::ImageCopy& r = regions[i];

            r.srcSubresource.aspectMask     = src.aspectMask;
            r.srcSubresource.mipLevel       = i;
            r.srcSubresource.baseArrayLayer = 0;
            r.srcSubresource.layerCount     = layerCount;

            r.dstSubresource.aspectMask     = aspectMask;
            r.dstSubresource.mipLevel       = i;
            r.dstSubresource.baseArrayLayer = 0;
            r.dstSubresource.layerCount     = layerCount;

            r.extent.width  = std::max(size.width  >> i, 1u);
            r.extent.height = std::max(size.height >> i, 1u);
            r.extent.depth  = 1u; // 2D array / cube 都是 1
        }
        command.copyImage(src.image, vk::ImageLayout::eTransferSrcOptimal, image, vk::ImageLayout::eTransferDstOptimal, regions);
    }

    void Image::set_layout(vk::CommandBuffer command, vk::ImageLayout newLayout, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess){
        vk::AccessFlags srcAccess;
        vk::PipelineStageFlags srcStage;
        if (layout == newLayout) return;

        if (layout == vk::ImageLayout::eUndefined){
            srcStage = vk::PipelineStageFlagBits::eTopOfPipe;
            srcAccess = vk::AccessFlagBits::eNone;
        }
        else if (layout == vk::ImageLayout::eGeneral){
            srcStage  = vk::PipelineStageFlagBits::eAllCommands;
            srcAccess = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        }
        else if (layout == vk::ImageLayout::eTransferSrcOptimal){
            srcStage  = vk::PipelineStageFlagBits::eTransfer;
            srcAccess = vk::AccessFlagBits::eTransferRead;
        }
        else if (layout == vk::ImageLayout::eTransferDstOptimal){
            srcStage  = vk::PipelineStageFlagBits::eTransfer;
            srcAccess = vk::AccessFlagBits::eTransferWrite;
        }
        else if (layout == vk::ImageLayout::eShaderReadOnlyOptimal){
            srcStage  = vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eComputeShader;
            srcAccess = vk::AccessFlagBits::eShaderRead;
        }
        else if (layout == vk::ImageLayout::eColorAttachmentOptimal){
            srcStage  = vk::PipelineStageFlagBits::eColorAttachmentOutput;
            srcAccess = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
        }
        else if (layout == vk::ImageLayout::eDepthStencilAttachmentOptimal){
            srcStage  = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests;
            srcAccess = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite;
        }
        else if(layout == vk::ImageLayout::eDepthStencilReadOnlyOptimal){
            srcStage  = vk::PipelineStageFlagBits::eTopOfPipe;
            srcAccess = vk::AccessFlagBits::eNone;
        }
        else if (layout == vk::ImageLayout::ePresentSrcKHR){
            srcStage  = vk::PipelineStageFlagBits::eTopOfPipe;
            srcAccess = vk::AccessFlagBits::eNone;
        }

        // if (newLayout == vk::ImageLayout::eTransferSrcOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eTransfer;
        //     dstAccess = vk::AccessFlagBits::eTransferRead;
        // }
        // else if (newLayout == vk::ImageLayout::eTransferDstOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eTransfer;
        //     dstAccess = vk::AccessFlagBits::eTransferWrite;
        // }
        // else if (newLayout == vk::ImageLayout::eShaderReadOnlyOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eComputeShader;
        //     dstAccess = vk::AccessFlagBits::eShaderRead;
        // }
        // else if (newLayout == vk::ImageLayout::eColorAttachmentOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        //     dstAccess = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
        // }
        // else if (newLayout == vk::ImageLayout::eDepthStencilAttachmentOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests;
        //     dstAccess = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite;
        // }
        // else if (newLayout == vk::ImageLayout::ePresentSrcKHR){
        //     dstStage  = vk::PipelineStageFlagBits::eBottomOfPipe;
        //     dstAccess = vk::AccessFlagBits::eNone;
        // }
        // else if (newLayout == vk::ImageLayout::eGeneral){
        //     dstStage  = vk::PipelineStageFlagBits::eAllCommands;
        //     dstAccess = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        // }
        // else if (newLayout == vk::ImageLayout::eDepthStencilReadOnlyOptimal){
        //     dstStage  = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests;
        //     dstAccess = vk::AccessFlagBits::eDepthStencilAttachmentRead;
        // }
        set_layout(command, newLayout, srcStage, srcAccess, dstStage, dstAccess);
    }

    void Image::set_layout(vk::CommandBuffer command, vk::ImageLayout newLayout, vk::PipelineStageFlags srcStage, vk::AccessFlags srcAccess, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess){
        command.pipelineBarrier(srcStage, dstStage, {},{}, {},
            vk::ImageMemoryBarrier(srcAccess, dstAccess, layout, newLayout, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, image,
            vk::ImageSubresourceRange(aspectMask, 0, mipLevels, 0, arrayLayer))
        );

        layout = newLayout;
    }

    void Image::destroy(vk::Device device, vma::Allocator allocator){
        // if(image != VK_NULL_HANDLE)device.destroyImage(image);
        // if(memory != VK_NULL_HANDLE)device.freeMemory(memory);
        
        if(view != VK_NULL_HANDLE)device.destroyImageView(view);
        if(image != VK_NULL_HANDLE)allocator.destroyImage(image, allocation);
        view = VK_NULL_HANDLE;
        image = VK_NULL_HANDLE;
        // memory = VK_NULL_HANDLE;
        layout = vk::ImageLayout::eUndefined;
    }
}