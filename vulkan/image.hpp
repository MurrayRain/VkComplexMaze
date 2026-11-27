#ifndef VULKAN_IMAGE_HPP
#define VULKAN_IMAGE_HPP
#include <cstring>
#include "buffer.hpp"
namespace vulkan{
    struct Image{
        vk::Image image;
        vk::Format format;
        vk::Extent3D size;
        vk::ImageView view;
        uint32_t mipLevels;
        uint32_t arrayLayer;
        uint32_t pixelSize = 4;
        vk::ImageLayout layout;
        vma::Allocation allocation;
        vk::ImageAspectFlags aspectMask;
    public:
        Image() = default;
        ~Image() = default;
        inline bool operator==(vk::Image img)const noexcept{
            return image == img;
        }
        inline bool operator!=(vk::Image img)const noexcept{
            return image != img;
        }
        template <typename ImageType>
        void copy(vk::Device device, vma::Allocator allocator, const ImageType* datas, uint32_t count, vk::Queue queue, vk::CommandPool pool) {
            std::vector<ImageType*>imageDatas(count);
            const uint32_t imageSize = size.width * size.height * size.depth * pixelSize;
            for (size_t i = 0; i < count; i++) {
                imageDatas[i] = new ImageType[imageSize];
                memcpy(imageDatas[i], datas + imageSize * i, imageSize);
            }
            copy(device, allocator, imageDatas, queue, pool);
            for (size_t i = 0; i < count; i++) {
                delete[]imageDatas[i];
            }
        }
        template <typename ImageType>
        void copy(vk::Device device, vma::Allocator allocator, const std::vector<ImageType>& datas, vk::Queue queue, vk::CommandPool pool) {
            Buffer tempStorageBuffer;
            const uint32_t imageSize = size.width * size.height * size.depth * pixelSize;
            BufferBuilder builder(allocator, imageSize * datas.size(), vk::BufferUsageFlagBits::eTransferSrc);
            tempStorageBuffer = builder.set_memory_usage(vma::MemoryUsage::eCpuToGpu).build();
            for (size_t i = 0; i < datas.size(); i++) {
                tempStorageBuffer.update(allocator, imageSize, datas[i], i * imageSize);
            }
            vk::CommandBuffer command = BeginSingleTimeCommands(device, pool);
            copy(command, tempStorageBuffer, datas.size(), vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits::eFragmentShader, vk::AccessFlagBits::eShaderRead);
            EndSingleTimeCommands(command, queue, device, pool);
            allocator.destroyBuffer(tempStorageBuffer.buffer, tempStorageBuffer.allocation);
        }
        void copy(vk::CommandBuffer command, Image&src);
        vk::ImageLayout copy(vk::CommandBuffer command, const Buffer& srcBuffer, uint32_t imageCount, vk::ImageLayout dstLayout, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess);
        //或许可以放到全局?
        void destroy(vk::Device device, vma::Allocator allocator);
        void set_layout(vk::CommandBuffer command, vk::ImageLayout newLayout, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess);
        void set_layout(vk::CommandBuffer command, vk::ImageLayout newLayout, vk::PipelineStageFlags srcStage, vk::AccessFlags srcAccess, vk::PipelineStageFlags dstStage, vk::AccessFlags dstAccess);
    private:
        vk::CommandBuffer BeginSingleTimeCommands(vk::Device device, vk::CommandPool pool);
        void EndSingleTimeCommands(vk::CommandBuffer command, vk::Queue queue, vk::Device device, vk::CommandPool pool);
    };
    class ImageBuilder{
        bool needView = false;
        vk::Device device;
        vk::Format format;
        vk::Extent3D size;
        uint32_t pixelSize = 4;
        uint32_t mipLevels = 1;
        uint32_t arrayLayer = 1;
        vma::Allocator allocator;
        vk::ImageUsageFlags usage;
        vk::ImageCreateFlagBits flags = {};
        vk::ImageViewCreateFlags viewFlags = {};
        vk::ImageType imageType = vk::ImageType::e2D;
        vk::ImageTiling tiling = vk::ImageTiling::eOptimal;
        vk::ImageViewType viewType = vk::ImageViewType::e2D;
        vma::MemoryUsage memoryUsage = vma::MemoryUsage::eAuto;
        vk::ImageAspectFlags aspectMask = vk::ImageAspectFlagBits::eColor;
        vk::SampleCountFlagBits samplesCount = vk::SampleCountFlagBits::e1;
    public:
        ImageBuilder(vk::Device device, vma::Allocator allocator, const vk::Extent3D&size, vk::ImageUsageFlags usage, vk::Format format);
        ImageBuilder(vk::Device device, vma::Allocator allocator, uint32_t width, uint32_t height, vk::ImageUsageFlags usage, vk::Format format);
        ~ImageBuilder();

        Image build();
        // vkb::Result<vk::ImageView>build_view(vk::Device device, vk::Image image);

        auto&set_aspect_mask(vk::ImageAspectFlags aspectMask){
            this->aspectMask = aspectMask;
            return *this;
        }
        auto&set_array_layer(uint32_t arrayLayer){
            this->arrayLayer = arrayLayer;
            return *this;
        }
        auto&set_flags(vk::ImageCreateFlagBits flags){
            this->flags = flags;
            return *this;
        }
        auto&set_view_flags(vk::ImageViewCreateFlags viewFlags){
            this->viewFlags = viewFlags;
            return *this;
        }
        auto&set_image_type(vk::ImageType imageType){
            this->imageType = imageType;
            return *this;
        }
        auto&set_mipmap_levels(uint32_t mipLevels){
            this->mipLevels = mipLevels;
            return *this;
        }
        auto&set_memory_usage(vma::MemoryUsage memoryUsage){
            this->memoryUsage = memoryUsage;
            return *this;
        }
        auto&set_pixel_size(uint32_t pixelSize){
            this->pixelSize = pixelSize;
            return *this;
        }
        auto&set_sample_count(vk::SampleCountFlagBits samplesCount){
            this->samplesCount = samplesCount;
            return *this;
        }
        auto&set_tiling(vk::ImageTiling tiling){
            this->tiling = tiling;
            return *this;
        }
        auto&set_view_type(vk::ImageViewType viewType){
            this->viewType = viewType;
            return *this;
        }
        auto&need_view(){
            needView = true;
            return *this;
        }
    };
}
#endif