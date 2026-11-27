#ifndef VULKAN_PRIMITIVE_HPP
#define VULKAN_PRIMITIVE_HPP
#include "buffer.hpp"
namespace vulkan{
    struct Mesh{
        Buffer index;
        Buffer vertex;
        uint32_t indexCount;
        uint32_t vertexCount;
        vk::IndexType indexType = vk::IndexType::eUint16;
        
        auto&bind(vk::CommandBuffer command) const noexcept{
            vk::DeviceSize offset = 0;
            if(vertex != VK_NULL_HANDLE)command.bindVertexBuffers(0, 1, &vertex.buffer, &offset);
            if(index != VK_NULL_HANDLE)command.bindIndexBuffer(index.buffer, offset, indexType);
            return *this;
        }

        void destroy(vma::Allocator allocator);

        void draw(vk::CommandBuffer command, uint32_t vertexOffset = 0, uint32_t firstIndex = 0)const noexcept;
    };
    class MeshBuilder{
        uint32_t vertexCount = 0;
        vma::Allocator allocator;
        vk::DeviceSize indexSize;
        vk::DeviceSize vertexSize;
        bool bAddTransferUsageFlags;
        vk::IndexType indexType = vk::IndexType::eUint16;
        vma::MemoryUsage memoryUsage = vma::MemoryUsage::eAuto;
    public:
        MeshBuilder(vma::Allocator allocator, vk::DeviceSize vertexSize);
        MeshBuilder(vma::Allocator allocator, vk::DeviceSize indexSize, vk::DeviceSize vertexSize);
        ~MeshBuilder() = default;
        auto&set_vertex_count(uint32_t vertexCount){
            this->vertexCount = vertexCount;
            return *this;
        }
        auto&set_index_type(vk::IndexType indexType){
            this->indexType = indexType;
            return *this;
        }
        auto&set_memory_usage(vma::MemoryUsage usage){
            this->memoryUsage = usage;
            return *this;
        }
        auto&add_transfer_usage_flags(){
            bAddTransferUsageFlags = true;
            return *this;
        }
        Mesh build();
    };
}
#endif