#ifndef PIPELINE_INCLUDE_HPP
#define PIPELINE_INCLUDE_HPP
#include <string>
#include <vector>
#include "image.hpp"
#include <vulkan/vulkan.hpp>
namespace vulkan{
	class PipelineCacheBuilder{
		vk::Device device;
		std::string file = "";
	public:
		PipelineCacheBuilder(vk::Device device);
		~PipelineCacheBuilder() = default;
		PipelineCacheBuilder&set_cache_file(const std::string&file){
			this->file = file;
			return *this;
		}
		vk::PipelineCache build();
	};
	void destroy_pipeline_cache(vk::Device device, vk::PipelineCache cache, const std::string&file);
}
namespace vulkan{
	class PipelineBuilder{
		uint32_t subpass = 0;
		vk::Device device = VK_NULL_HANDLE;
		vk::PipelineCache cache = VK_NULL_HANDLE;
		vk::PipelineLayout layout = VK_NULL_HANDLE;

		std::vector<vk::Rect2D>scissors = {};
		std::vector<vk::Viewport>viewports = {};

		std::vector<vk::DynamicState>dynamicStates;

		vk::RenderPass renderPass = VK_NULL_HANDLE;

		std::vector<vk::Format>swapchainFormats;
		vk::PipelineRenderingCreateInfo rendering;
		std::vector<vk::PipelineShaderStageCreateInfo>shaderStages;

		std::vector<vk::VertexInputBindingDescription>bindingDescriptions;
		std::vector<vk::VertexInputAttributeDescription>attributeDescriptions;

		vk::PipelineRasterizationStateCreateInfo rasterizationState = vk::PipelineRasterizationStateCreateInfo();
		vk::PipelineTessellationStateCreateInfo tessellationState = vk::PipelineTessellationStateCreateInfo({}, 4);
		vk::PipelineMultisampleStateCreateInfo multisampleState = vk::PipelineMultisampleStateCreateInfo({}, vk::SampleCountFlagBits::e1);
		vk::PipelineDepthStencilStateCreateInfo depthStencilState = vk::PipelineDepthStencilStateCreateInfo({}, vk::False, vk::True, vk::CompareOp::eLess);
		vk::PipelineInputAssemblyStateCreateInfo inputAssemblyState = vk::PipelineInputAssemblyStateCreateInfo({}, vk::PrimitiveTopology::eTriangleList, vk::False);

		vk::PipelineColorBlendAttachmentState blendAttachmentState = vk::PipelineColorBlendAttachmentState();//等到遇到需要多个的时候在考虑多个吧
	public:
		PipelineBuilder(vk::Device device, vk::PipelineLayout layout, vk::PipelineCache cache = VK_NULL_HANDLE);
		~PipelineBuilder() = default;
		auto&add_vertex_input_binding(uint32_t binding, uint32_t stride, vk::VertexInputRate inputRate = vk::VertexInputRate::eVertex){
			bindingDescriptions.push_back(vk::VertexInputBindingDescription({ binding, stride, inputRate }));
			return *this;
		}
		auto&add_vert_input_attribute(uint32_t location, vk::Format format, vk::DeviceSize offset, uint32_t binding = 0){
			attributeDescriptions.push_back(vk::VertexInputAttributeDescription(location, binding, format, offset));
			return *this;
		}
		auto&add_viewport(const vk::Viewport&viewport){
			viewports.push_back(viewport);
			return *this;
		}
		auto&add_scissor(const vk::Rect2D&scissor){
			scissors.push_back(scissor);
			return *this;
		}
		auto&add_dynamic_state(vk::DynamicState dynamicState){
			dynamicStates.push_back(dynamicState);
			return *this;
		}
		auto&enable_dynamic_rendering(vk::Format swapchain, vk::Format depth){
			rendering.depthAttachmentFormat = depth;
			swapchainFormats.push_back(swapchain);
			rendering.colorAttachmentCount = swapchainFormats.size();
			rendering.pColorAttachmentFormats = swapchainFormats.data();
			return *this;
		}
		auto&enable_dynamic_rendering(const std::vector<vk::Format>&swapchains, vk::Format depth){
			swapchainFormats = swapchains;
			rendering.depthAttachmentFormat = depth;
			rendering.colorAttachmentCount = swapchainFormats.size();
			rendering.pColorAttachmentFormats = swapchainFormats.data();
			return *this;
		}
		auto&enable_color_blend(vk::BlendFactor srcColorBlendFactor, vk::BlendFactor dstColorBlendFactor, vk::BlendFactor srcAlphaBlendFactor, vk::BlendFactor dstAlphaBlendFactor){
			blendAttachmentState.blendEnable = vk::True;
			// blendAttachmentState.alphaBlendOp = vk::BlendOp::eAdd;
			// blendAttachmentState.colorBlendOp = vk::BlendOp::eAdd;
			blendAttachmentState.srcColorBlendFactor = srcColorBlendFactor;
			blendAttachmentState.dstColorBlendFactor = dstColorBlendFactor;
			blendAttachmentState.srcAlphaBlendFactor = srcAlphaBlendFactor;
			blendAttachmentState.dstAlphaBlendFactor = dstAlphaBlendFactor;
			return *this;
		}
		auto&enable_color_blend(){
			// result.rgb = src.rgb * src.a + dst.rgb * (1 - src.a)
			// result.a   = src.a   * 1     + dst.a   * (1 - src.a)
			return enable_color_blend(vk::BlendFactor::eSrcAlpha, vk::BlendFactor::eOneMinusSrcAlpha, vk::BlendFactor::eOne, vk::BlendFactor::eOneMinusSrcAlpha);
		}
		auto&enable_depth_test(vk::CompareOp depthCompareOp = vk::CompareOp::eLess, vk::Bool32 depthWriteEnable = vk::True){
			depthStencilState.depthTestEnable = vk::True;
			depthStencilState.depthCompareOp = depthCompareOp;
			depthStencilState.depthWriteEnable = depthWriteEnable;
			return *this;
		}
		auto&enable_stencil_test(vk::StencilOpState front, vk::StencilOpState back){
			depthStencilState.back = back;
			depthStencilState.front = front;
			depthStencilState.stencilTestEnable = vk::True;
			return *this;
		}
		auto&enable_stencil_test(vk::StencilOpState state){
			return enable_stencil_test(state, state);
		}

		auto&set_patch_control_points(uint32_t patchControlPoints){
			tessellationState.patchControlPoints = patchControlPoints;
			return *this;
		}
		auto&set_color_write_mask(vk::ColorComponentFlags colorWriteMask){
			blendAttachmentState.colorWriteMask = colorWriteMask;//这个成员会影响到最终写入颜色附件的像素
			return *this;
		}
		auto&set_multi_sample_count(vk::SampleCountFlagBits sampleCount){
			multisampleState.rasterizationSamples = sampleCount;
			return *this;
		}
		auto&set_topology(vk::PrimitiveTopology topology, vk::Bool32 primitiveRestartEnable = vk::False){
			inputAssemblyState.topology = topology;
			inputAssemblyState.primitiveRestartEnable = primitiveRestartEnable;
			return *this;
		}
		auto&set_polygon_mode(vk::PolygonMode polygonMode){
			rasterizationState.polygonMode = polygonMode;
			return *this;
		}
		auto&set_cull_mode(vk::CullModeFlags cullMode){
			rasterizationState.cullMode = cullMode;
			return *this;
		}
		auto&set_front_face(vk::FrontFace frontFace){
			rasterizationState.frontFace = frontFace;
			return *this;
		}
		auto&set_line_width(float lineWidth){
			rasterizationState.lineWidth = lineWidth;
			return *this;
		}

		auto&set_render_pass(vk::RenderPass renderPass){
			this->renderPass = renderPass;
			return *this;
		}
		auto&set_subpass(uint32_t subpass){
			this->subpass = subpass;
			return *this;
		}

		PipelineBuilder&add_fragment_shader(const std::string&shader);
		PipelineBuilder&add_geometry_shader(const std::string&shader);
		PipelineBuilder&add_mesh_shader(const std::string&shader);
		PipelineBuilder&add_task_shader(const std::string&shader);
		PipelineBuilder&add_tessellation_control_shader(const std::string&shader);
		PipelineBuilder&add_tessellation_evaluation_shader(const std::string&shader);
		PipelineBuilder&add_vertex_shader(const std::string&shader);

		PipelineBuilder&add_compute_shader(const std::string&shader);

		PipelineBuilder&add_fragment_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_geometry_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_mesh_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_task_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_tessellation_control_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_tessellation_evaluation_shader(const uint32_t *pCode, uint32_t size);
		PipelineBuilder&add_vertex_shader(const uint32_t *pCode, uint32_t size);

		PipelineBuilder&add_compute_shader(const uint32_t *pCode, uint32_t size);

		// PipelineBuilder&remove_fragment_shader();
		// PipelineBuilder&remove_geometry_shader();
		// PipelineBuilder&remove_mesh_shader();
		// PipelineBuilder&remove_task_shader();
		// PipelineBuilder&remove_tessellation_control_shader();
		// PipelineBuilder&remove_tessellation_evaluation_shader();
		// PipelineBuilder&remove_vertex_shader();

		// PipelineBuilder&remove_compute_shader();
		
		// GraphicsPipelineBuilder&add_fragment_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_geometry_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_mesh_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_task_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_tessellation_control_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_tessellation_evaluation_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);
		// GraphicsPipelineBuilder&add_vertex_shader(const uint32_t *pCode, uint32_t size, const vk::SpecializationMapEntry *pSpecializationMapEntry, const void *pData);

		vk::ResultValue<vk::Pipeline>build();
	};
}
#endif
