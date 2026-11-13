#pragma once
#include "GraphicDevice.h"

namespace VKE
{
	struct PipelineConfigInfo {
		VkViewport viewport;//视口大小
		VkRect2D scissor;//裁剪矩形
		VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo;//顶点输入组装器阶段
		VkPipelineRasterizationStateCreateInfo rasterizationInfo;//光栅化阶段
		VkPipelineMultisampleStateCreateInfo multisampleInfo;//多重采样阶段
		VkPipelineColorBlendAttachmentState colorBlendAttachment;//颜色混合方式
		VkPipelineColorBlendStateCreateInfo colorBlendInfo;//颜色混合阶段
		VkPipelineDepthStencilStateCreateInfo depthStencilInfo;//深度测试阶段
		VkPipelineLayout pipelineLayout = nullptr;//管线布局，defaultPipelineConfigInfo函数不会设置，需要手动指明
		VkRenderPass renderPass = nullptr;//渲染通道，defaultPipelineConfigInfo函数不会设置，需要手动指明
		uint32_t subpass = 0;//渲染子通道，defaultPipelineConfigInfo函数不会设置，需要手动指明
	};

	class GraphicPipeline
	{
	public:
		GraphicPipeline(
			GraphicDevice& device,
			const std::string& vertFilepath,
			const std::string& fragFilepath,
			PipelineConfigInfo& configInfo);
		~GraphicPipeline();

		GraphicPipeline(const GraphicPipeline&) = delete;
		void operator=(const GraphicPipeline&) = delete;

		void bind(VkCommandBuffer commandbuffer);
		static PipelineConfigInfo defaultPipelineConfigInfo(uint32_t width, uint32_t height);

	private:
		static std::vector<char> readFile(const std::string& filepath);

		void createGraphicsPipeline(
			const std::string& vertFilepath,
			const std::string& fragFilepath,
			PipelineConfigInfo& configInfo);
		void createShaderModule(const std::vector<char>& code, VkShaderModule* shaderModule);

		GraphicDevice& m_Device;
		VkPipeline graphicsPipeline;
		VkShaderModule vertShaderModule;
		VkShaderModule fragShaderModule;
	};
}
