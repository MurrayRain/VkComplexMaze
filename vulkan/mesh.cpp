#include "mesh.hpp"
namespace vulkan{
    void Mesh::destroy(vma::Allocator allocator){
        // index.destroy(allocator);
        // vertex.destroy(allocator);
        allocator.destroyBuffer(index.buffer, index.allocation);
        allocator.destroyBuffer(vertex.buffer, vertex.allocation);
        vertexCount = 0;
        indexCount = 0;
    }
    void Mesh::draw(vk::CommandBuffer command, uint32_t vertexOffset, uint32_t firstIndex) const noexcept{
        if(index != VK_NULL_HANDLE){
            command.drawIndexed(indexCount, 1, firstIndex, vertexOffset, 0);
        }
        else if(vertex != VK_NULL_HANDLE){
            command.draw(vertexCount, 1, vertexOffset, 0);
        }
    }

    MeshBuilder::MeshBuilder(vma::Allocator allocator, vk::DeviceSize vertexSize){
        this->indexSize = 0;
        this->allocator = allocator;
        this->vertexSize = vertexSize;
    }

    MeshBuilder::MeshBuilder(vma::Allocator allocator, vk::DeviceSize indexSize, vk::DeviceSize vertexSize){
        this->allocator = allocator;
        this->indexSize = indexSize;
        this->vertexSize = vertexSize;
    }

    Mesh MeshBuilder::build(){
        Mesh primitive;
        primitive.indexType = indexType;
        primitive.vertexCount = vertexCount;
        if(vertexSize > 0){
            vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eVertexBuffer;
            if(bAddTransferUsageFlags){
                usage |= vk::BufferUsageFlagBits::eTransferDst;
            }
            BufferBuilder builder(allocator, vertexSize, usage);
            primitive.vertex = builder.set_memory_usage(memoryUsage).build();
        }
        if(indexSize > 0){
            const uint32_t indexCount = static_cast<uint32_t>(indexType == vk::IndexType::eUint16?indexSize / sizeof(uint16_t):indexSize / sizeof(uint32_t));
            primitive.indexCount = indexCount;
            vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eIndexBuffer;
            if(bAddTransferUsageFlags){
                usage |= vk::BufferUsageFlagBits::eTransferDst;
            }
            BufferBuilder builder(allocator, indexSize, usage);
            primitive.index = builder.set_memory_usage(memoryUsage).build();
        }
        return primitive;
    }
}