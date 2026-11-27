#ifndef VULKAN_BUFFER_HPP
#define VULKAN_BUFFER_HPP
#include <vulkan/vulkan.hpp>
#include <vma/vk_mem_alloc.hpp>
#ifndef ALIGN
//如果val比alignment小，则返回alignment，否则如果val大于alignment但小于alignment*2则返回alignment*2以此类推
#define ALIGN(val, alignment)((val + alignment - 1) & ~(alignment - 1))
#endif
namespace vulkan{
    struct Buffer{
        //因为更新描述符的时候，写死这个成员，所以这个成员必须承担步长和大小的作用
        vk::DeviceSize size = 0;
        // vk::DeviceSize stride = 0;
        void *pMappedData = nullptr;
        vk::Buffer buffer = VK_NULL_HANDLE;
        vma::Allocation allocation = VK_NULL_HANDLE;
        Buffer() = default;
        // Buffer(const Buffer&) = delete;
        ~Buffer() = default;
        inline bool operator==(vk::Buffer buffer)const noexcept{
            return this->buffer == buffer;
        }
        inline bool operator!=(vk::Buffer buffer)const noexcept{
            return this->buffer != buffer;
        }
        
        // void barrier(vk::CommandBuffer command, vk::PipelineStageFlags srcStageMask, vk::PipelineStageFlags dstStageMask, vk::AccessFlags srcAccessMask, vk::AccessFlags dstAccessMask);

        // //或许应该放在全局函数?
        // void destroy(vma::Allocator allocator);

        void update(vma::Allocator allocator, const void * pData);
        void update(vma::Allocator allocator, vk::DeviceSize size, const void * pData, vk::DeviceSize offset = 0);

        void update(vk::Device device, const vulkan::Buffer&buffer, vk::Queue queue, vk::CommandPool pool);
        void update(vk::Device device, vma::Allocator allocator, const void *pData, vk::Queue queue, vk::CommandPool pool);

    };
    class BufferBuilder{
        bool keepMapped = false;
        //因为更新描述符的时候，写死这个成员，所以这个成员必须承担步长和大小的作用
        vk::DeviceSize size = 0;
        // vk::DeviceSize stride = 0;
        uint32_t dynamicCount = 1;
        vk::BufferUsageFlags usage;
        vma::Allocator allocator = VK_NULL_HANDLE;
        vma::MemoryUsage memoryUsage = vma::MemoryUsage::eAuto;
    public:
        BufferBuilder(vma::Allocator allocator, vk::DeviceSize size, vk::BufferUsageFlags usage);
        BufferBuilder(vma::Allocator allocator, vk::DeviceSize stride, uint32_t dynamicCount, vk::BufferUsageFlags usage);
        ~BufferBuilder();
        
        auto&enable_keep_mapped(){
            this->keepMapped = true;
            return *this;
        }
        auto&set_size(vk::DeviceSize size){
            this->size = size;
            return *this;
        }
        // auto&set_stride(vk::DeviceSize stride){
        //     this->stride = stride;
        //     return *this;
        // }
        auto&set_dynamic_count(uint32_t count){
            this->dynamicCount= count;
            return *this;
        }
        auto&set_memory_usage(vma::MemoryUsage usage){
            this->memoryUsage = usage;
            return *this;
        }

        Buffer build();
    };   
}
#endif