#ifndef GRID_H
#define GRID_H
#include "mglm.hpp"
#include "glm/glm.hpp"
#include "vulkan/primitive.hpp"
//该宏作用:如果val比alignment小，则返回alignment，否则如果val大于alignment但小于alignment*2则返回alignment*2以此类推
#define ALIGN(val, alignment)((val + alignment - 1) & ~(alignment - 1))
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
    vulkan::Primitive mGrid;
public:
    Grid(/* args */) = default;
    ~Grid() = default;

    virtual void Cleanup(const vulkan::Device&device);

    virtual void Draw(vk::CommandBuffer command, vk::PipelineLayout layout);

    virtual void Update(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool);
};
class Tesseract{
    vulkan::Primitive mEdge;
    vulkan::Primitive mTesseract;
    void CreateEdge(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool);
    void CreateTesseract(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool);
public:
    Tesseract(/* args */);
    ~Tesseract();

    virtual void Cleanup(const vulkan::Device&device);

    virtual void Draw(vk::CommandBuffer command, vk::PipelineLayout layout);
    virtual void DrawEdge(vk::CommandBuffer command, vk::PipelineLayout layout);

    virtual void Update(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool);

    inline void Bind(vk::CommandBuffer command)const noexcept{
        mTesseract.Bind(command);
    }
    inline void Draw(vk::CommandBuffer command, uint32_t vertexOffset = 0)const noexcept{
        mTesseract.Draw(command, vertexOffset);
    }
};

#endif