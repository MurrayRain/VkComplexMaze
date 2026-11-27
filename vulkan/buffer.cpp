#include "buffer.hpp"
#include "framework.hpp"
namespace vulkan{
    // void Buffer::destroy(vma::Allocator allocator){
    //     allocator.destroyBuffer(buffer, allocation);
    //     buffer = VK_NULL_HANDLE;
    //     allocation = VK_NULL_HANDLE;
    // //     device.destroyBuffer(buffer);
    // //     device.freeMemory(memory);
    // //     buffer = VK_NULL_HANDLE;
    // //     memory= VK_NULL_HANDLE;
    // }

    void Buffer::update(vma::Allocator allocator, const void *pData){
        update(allocator, size, pData, 0);
    }
    void Buffer::update(vma::Allocator allocator, vk::DeviceSize size, const void *pData, vk::DeviceSize offset){
        if(pMappedData){
            std::memcpy((char *)pMappedData + offset, pData, size);
        }
        else{
            void *data = allocator.mapMemory(allocation);
            std::memcpy((char *)data + offset, pData, size);
            allocator.unmapMemory(allocation);    
        }
    }
    void Buffer::update(vk::Device device, vma::Allocator allocator, const void *pData, vk::Queue queue, vk::CommandPool pool){
        Buffer temporary;
        BufferBuilder builder(allocator, size, vk::BufferUsageFlagBits::eTransferSrc);
        temporary = builder.set_memory_usage(vma::MemoryUsage::eCpuToGpu).build();
        temporary.update(allocator, size, pData);

        update(device, temporary, queue, pool);

        allocator.destroyBuffer(temporary.buffer, temporary.allocation);
        // temporary.destroy(allocator);
    }
    void Buffer::update(vk::Device device, const vulkan::Buffer &buffer, vk::Queue queue, vk::CommandPool pool){
        auto command = framework::BeginSingleTimeCommands(device, pool);
        command.copyBuffer(buffer.buffer, this->buffer, vk::BufferCopy(0, 0, size));
        framework::EndSingleTimeCommands(command, queue, device, pool);
    }
    BufferBuilder::BufferBuilder(vma::Allocator allocator, vk::DeviceSize size, vk::BufferUsageFlags usage){
        this->size = size;
        this->usage = usage;
        this->allocator = allocator;
    }

    BufferBuilder::BufferBuilder(vma::Allocator allocator, vk::DeviceSize stride, uint32_t dynamicCount, vk::BufferUsageFlags usage){
        this->usage = usage;
        this->size = stride;
        // this->stride = stride;
        this->allocator = allocator;
        this->dynamicCount = dynamicCount;
    }

    BufferBuilder::~BufferBuilder(){
    }

    Buffer BufferBuilder::build(){
        Buffer buffer;
        buffer.size = size;
        // buffer.stride = stride;
        vma::AllocationCreateInfo allocCI{};
        allocCI.usage = memoryUsage;
        if (keepMapped) {
            allocCI.flags = vma::AllocationCreateFlagBits::eMapped | vma::AllocationCreateFlagBits::eHostAccessSequentialWrite;
        }
        vma::AllocationInfo allocationInfo;
        std::tie(buffer.allocation, buffer.buffer) = allocator.createBuffer(vk::BufferCreateInfo({}, size * dynamicCount, usage, vk::SharingMode::eExclusive), allocCI, allocationInfo);
        if(keepMapped)buffer.pMappedData = allocationInfo.pMappedData;
        return buffer;
    }

}