#ifndef GRID_H
#define GRID_H
#include <map>
#include "glm/glm.hpp"
#include "vulkan/mesh.hpp"
struct Vertex {
    glm::vec4 pos;
    glm::vec3 color;
    Vertex(){
        
    }
    Vertex(const glm::vec4&pos, const glm::vec3&color){
        this->pos = pos;
        this->color = color;
    }
    static vk::VertexInputBindingDescription inputBindingDescription(uint32_t binding) {
        return vk::VertexInputBindingDescription({ binding, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX });
    }
    static vk::VertexInputAttributeDescription inputAttributeDescription(uint32_t location, vk::Format format, uint32_t offset, uint32_t binding = 0){
        vk::VertexInputAttributeDescription info;
        info.offset = offset;
        info.format = format;
        info.binding = binding;
        info.location = location;
        return info;
    }
    static std::array<vk::VertexInputAttributeDescription, 2> inputAttributeDescriptions(uint32_t binding) {
        return { inputAttributeDescription(0, vk::Format::eR32G32B32A32Sfloat, 0, binding), inputAttributeDescription(1, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color), binding) };
    }
};
class Grid{
    vulkan::Mesh mGrid;
public:
    Grid(/* args */) = default;
    ~Grid() = default;

    virtual void Cleanup(vk::Device device, vma::Allocator allocator);

    virtual void Draw(vk::CommandBuffer command);

    virtual void Update(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool);
};
class Tesseract{
    vulkan::Mesh mEdge;
    vulkan::Mesh mTesseract;
    void CreateEdge(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool);
    void CreateTesseract(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool);
public:
    Tesseract(/* args */);
    ~Tesseract();

    virtual void Cleanup(vk::Device device, vma::Allocator allocator);

    virtual void Draw(vk::CommandBuffer command);
    virtual void DrawEdge(vk::CommandBuffer command);

    virtual void Update(vk::Device device, vma::Allocator allocator, vk::Queue graphics, vk::CommandPool pool);

    inline void Bind(vk::CommandBuffer command)const noexcept{
        mTesseract.bind(command);
    }
    inline void Draw(vk::CommandBuffer command, uint32_t vertexOffset = 0)const noexcept{
        mTesseract.draw(command, vertexOffset);
    }
};

#endif