#include <iostream>
#include <spdlog/spdlog.h>
#include "pipeline.hpp"
#include "framework.hpp"
uint32_t get_file_size(FILE *fp){
    uint32_t size = 0;
    if(fp){
        fseek(fp, 0, SEEK_END);
        size = ftell(fp);
        fseek(fp, 0, SEEK_SET);
    }
    return size;
}
template<typename DATATYPE>
uint32_t read_file(const std::string&file, std::vector<DATATYPE>&data){
    FILE *fp = fopen(file.c_str(), "rb");
    if(!fp){
        spdlog::error("in function {}:open file error,file name is {}", __FUNCTION__, file.c_str());
        perror("open file error");
        printf("in function %s: file is %s\n", __FUNCTION__, file.c_str());
        return 0;
    }
    uint32_t size = get_file_size(fp);
    data.resize(size / sizeof(DATATYPE));
    fread(data.data(), size, 1, fp);
    fclose(fp);
    return size;
}
bool write_file(const std::string &file, const void *data, uint32_t size){
    if(data == nullptr){
		printf("write file content error:data is nullptr\n");
        spdlog::error("in function {}:write file content error:data is nullptr", __FUNCTION__);
        return false;
    }
    FILE *fp = fopen(file.c_str(), "wb");
    if(!fp){
		spdlog::error("in function {}:open file error,file name is {}", __FUNCTION__, file.c_str());
        perror("open file error");
        printf("in function %s: file is %s\n", __FUNCTION__, file.c_str());
        return false;
    }
    fwrite(data, size, 1, fp);
    fclose(fp);
    return true;
}

// bool vulkan::Compute::Create(vk::Device device, vk::PipelineLayout layout, vk::PipelineCache cache){
//     if(shaderStages.empty()){
//         spdlog::error("in function {}:shaders is empty", __FUNCTION__);
//         device.destroyShaderModule(shaderStages[0].module);
//         return false;
//     }
//     vk::ComputePipelineCreateInfo info = {};
//     info.sType = vk::StructureType::eComputePipelineCreateInfo;
//     info.layout = layout;
//     info.stage = shaderStages[0];
//     auto result = device.createComputePipeline(cache, info);
//     if(result.result == vk::Result::eSuccess){
//         pipelines = result.value;
//         spdlog::debug("in function {}:pipelines:{:#x}", __FUNCTION__, (uintptr_t)(VkPipeline)pipelines);
//     }
//     else{
//         VK_CHECK_LOG(result.result);
//         device.destroyShaderModule(shaderStages[0].module);
//         return false;
//     }
//     device.destroyShaderModule(shaderStages[0].module);
//     return true;
// }
vulkan::PipelineCacheBuilder::PipelineCacheBuilder(vk::Device device){
    this->device = device;
}

vk::PipelineCache vulkan::PipelineCacheBuilder::build(){
    vk::PipelineCache cache = VK_NULL_HANDLE;
    std::vector<uint32_t>cacheData;
    vk::PipelineCacheCreateInfo info = {};
    int32_t result = read_file(file.c_str(), cacheData);
    if(result){
        info.initialDataSize = cacheData.size() * sizeof(uint32_t);
        info.pInitialData = cacheData.data();
    }
    cache = device.createPipelineCache(info);
    return cache;
}
bool isValidPipelineCacheData(vk::PhysicalDevice physicalDevice, const void *buffer, uint32_t size){
    if (size > 32) {
        uint32_t header;
        uint32_t version;
        uint32_t vendor;
        uint32_t deviceID;
        vk::PhysicalDeviceProperties deviceProperties = physicalDevice.getProperties();
        uint8_t pipelineCacheUUID[VK_UUID_SIZE] = {};

        memcpy(&header, (uint8_t *)buffer + 0, 4);
        memcpy(&version, (uint8_t *)buffer + 4, 4);
        memcpy(&vendor, (uint8_t *)buffer + 8, 4);
        memcpy(&deviceID, (uint8_t *)buffer + 12, 4);
        memcpy(pipelineCacheUUID, (uint8_t *)buffer + 16, VK_UUID_SIZE);

        auto printUuidBytes = [](uint8_t *uuid) {
            for (int i = 0; i < 16; i++) {
                std::cerr << (int)uuid[i];
                if (i % 4 == 3)
                    std::cerr << std::endl;
            }
            std::cerr << std::endl;
        };

        if (header <= 0) {
            std::cerr << "bad pipeline cache data header length" << std::endl;
            return false;
        }

        if (version != VK_PIPELINE_CACHE_HEADER_VERSION_ONE) {
            std::cerr << "unsupported cache header version" << std::endl;
            std::cerr << "cache contains: 0x" << version << std::endl;
        }

        if (vendor != deviceProperties.vendorID) {
            std::cerr << "vendor id mismatch" << std::endl;
            std::cerr << "cache contains: 0x" << vendor << std::endl;
            std::cerr << "driver expects: 0x" << deviceProperties.vendorID << std::endl;
            return false;
        }

        if (deviceID != deviceProperties.deviceID) {
            std::cerr << "device id mismatch" << std::endl;
            std::cerr << "cache contains: 0x" << deviceID << std::endl;
            std::cerr << "driver expects: 0x" << deviceProperties.deviceID << std::endl;
            return false;
        }

        if (memcmp(pipelineCacheUUID, deviceProperties.pipelineCacheUUID, sizeof(pipelineCacheUUID)) != 0) {
            std::cerr << "uuid mismatch" << std::endl;
            std::cerr << "cache contains: " << std::endl;
            printUuidBytes(pipelineCacheUUID);
            std::cerr << "driver expects:" << std::endl;
            printUuidBytes(deviceProperties.pipelineCacheUUID);
            return false;
        }

        return true;
    }
    return false;
}

vulkan::PipelineBuilder::PipelineBuilder(vk::Device device, vk::PipelineLayout layout, vk::PipelineCache cache){
    this->cache = cache;
    this->device = device;
    this->layout = layout;
    this->set_line_width(1.0f);
    this->set_color_write_mask(vk::ColorComponentFlagBits::eR| vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_fragment_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_fragment_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_geometry_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_geometry_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_mesh_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_mesh_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_task_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_task_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_tessellation_control_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_tessellation_control_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_tessellation_evaluation_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_tessellation_evaluation_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_vertex_shader(const std::string &shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_vertex_shader(data.data(), size);
}

vulkan::PipelineBuilder& vulkan::PipelineBuilder::add_compute_shader(const std::string & shader){
    std::vector<uint32_t>data;
    uint32_t size = read_file<uint32_t>(shader, data);
    return add_compute_shader(data.data(), size);
}

vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_fragment_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eFragment, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_fragment_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_geometry_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eGeometry, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_geometry_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_mesh_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eMeshEXT, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_mesh_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_task_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTaskEXT, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_task_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_tessellation_control_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTessellationControl, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_tessellation_control_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_tessellation_evaluation_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTessellationEvaluation, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_tessellation_evaluation_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_vertex_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eVertex, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
    // return add_vertex_shader(code, size, nullptr, nullptr);
}
vulkan::PipelineBuilder&vulkan::PipelineBuilder::add_compute_shader(const uint32_t *pCode, uint32_t size){
    shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eCompute, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main"));
    return *this;
}
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_fragment_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eFragment) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_geometry_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eGeometry) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_mesh_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eMeshEXT) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_task_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eTaskEXT) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_tessellation_control_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eTessellationControl) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_tessellation_evaluation_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eTessellationEvaluation) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_vertex_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eVertex) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }
// vulkan::PipelineBuilder &vulkan::PipelineBuilder::remove_compute_shader(){
//     auto shader = std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eCompute) != vk::ShaderStageFlags{};});
//     if(shader != shaderStages.end()){
//         device.destroyShaderModule((*shader).module);
//         shaderStages.erase(shader);
//     }
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_fragment_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eFragment, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_geometry_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eGeometry, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_mesh_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eMeshEXT, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_task_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTaskEXT, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_tessellation_control_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTessellationControl, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_tessellation_evaluation_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eTessellationEvaluation, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }
// vulkan::GraphicsPipelineBuilder&vulkan::GraphicsPipelineBuilder::add_vertex_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData){
//     const uint32_t mapEntryCount = pSpecializationMapEntry?1:0;
//     const size_t dataSize = pSpecializationMapEntry?pSpecializationMapEntry->size:0;
//     vk::SpecializationInfo specialization = initializers::specializationInfo(mapEntryCount, pSpecializationMapEntry, dataSize, pData);
//     shaderStages.push_back(vk::PipelineShaderStageCreateInfo({}, vk::ShaderStageFlagBits::eVertex, device.createShaderModule(vk::ShaderModuleCreateInfo({}, size, pCode)), "main", &specialization));
//     return *this;
// }

vk::ResultValue<vk::Pipeline> vulkan::PipelineBuilder::build(){
    vk::Result vk_result;
    vk::Pipeline pipeline = VK_NULL_HANDLE;
    //可以用类似的方式，判断是否要建立其他类型的管线
    if(std::find_if(shaderStages.begin(), shaderStages.end(), [](const vk::PipelineShaderStageCreateInfo& ci) {return (ci.stage & vk::ShaderStageFlagBits::eCompute) != vk::ShaderStageFlags{};}) != shaderStages.end()){
        auto result = device.createComputePipeline(cache, vk::ComputePipelineCreateInfo({}, shaderStages[0], layout));
        vk_result = result.result;
        if(result.result == vk::Result::eSuccess){
            pipeline = result.value;
        }
    }
    else{
        vk::PipelineDynamicStateCreateInfo dynamicStateinfo = vk::PipelineDynamicStateCreateInfo({}, dynamicStates);

        vk::PipelineColorBlendStateCreateInfo colorBlendState = vk::PipelineColorBlendStateCreateInfo({}, vk::False, vk::LogicOp::eClear, 1, &blendAttachmentState);
        // vk::PipelineColorBlendStateCreateInfo colorBlendState = vk::PipelineColorBlendStateCreateInfo({}, vk::False, vk::LogicOp::eClear, blendAttachmentState.size(), blendAttachmentState.data());
        vk::PipelineViewportStateCreateInfo viewportState = vk::PipelineViewportStateCreateInfo({}, viewports.empty()?1:viewports.size(), viewports.data(), scissors.empty()?1:scissors.size(), scissors.data());

        vk::PipelineVertexInputStateCreateInfo inputState = vk::PipelineVertexInputStateCreateInfo({}, bindingDescriptions, attributeDescriptions);

        auto result = device.createGraphicsPipeline(cache, vk::GraphicsPipelineCreateInfo({},
            shaderStages,
            &inputState,
            &inputAssemblyState,
            &tessellationState,
            &viewportState,
            &rasterizationState,
            &multisampleState,
            &depthStencilState,
            &colorBlendState,
            dynamicStates.empty()?nullptr:&dynamicStateinfo,
            layout,
            renderPass,
            subpass,
            {}, {}, renderPass == VK_NULL_HANDLE?&rendering:nullptr));
        vk_result = result.result;
        if(result.result == vk::Result::eSuccess){
            pipeline = result.value;
            spdlog::debug("in function {}:pipelines:{:#x}", __FUNCTION__, (uintptr_t)(VkPipeline)pipeline);
        }
    }
    for (auto&it:shaderStages){
        device.destroyShaderModule(it.module);
    }
    shaderStages.clear();
    return vk::ResultValue<vk::Pipeline>(vk_result, pipeline);
}

void vulkan::destroy_pipeline_cache(vk::Device device, vk::PipelineCache cache, const std::string&file){
    if(file != ""){
        auto cacheData = device.getPipelineCacheData(cache);
        write_file(file, cacheData.data(), cacheData.size() * sizeof(char));
    }
    if(cache != VK_NULL_HANDLE)device.destroyPipelineCache(cache);
}