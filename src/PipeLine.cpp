#include "PipeLine.h"
#include "Logger.h"
#include <filesystem>
#include <fstream>
#include <array>

namespace VKE {
	namespace Utils {
		static std::vector<char> readFile(const std::string& filepath) {
			std::ifstream file{ filepath, std::ios::ate | std::ios::binary };
			if (!file.is_open()) {
				throw std::runtime_error("failed to open file: " + filepath);
			}
			size_t fileSize = static_cast<size_t>(file.tellg());
			std::vector<char> buffer(fileSize);

			file.seekg(0);
			file.read(buffer.data(), fileSize);
			file.close();
			return buffer;
		}
		static void writeFile(const std::string& filepath, const std::vector<char>& data, size_t size)
		{
			std::ofstream file{ filepath, std::ios::out | std::ios::binary };
			if (!file.is_open())
			{
				LOG_ERROR("Failed to write files:{0}", filepath.c_str());
				return;
			}
			file.write(data.data(), size);
			file.flush();
			file.close();
		}
	}


	PipeLine::PipeLine(GraphicDevice& device, SwapChain& swap_chain)
		:Device(&device),Swap_chain(&swap_chain)
	{
		createPipeLine();
	}

	PipeLine::~PipeLine()
	{
		LOG_TRACE_VK("Destroy pipeline layout...");
		vkDestroyPipelineLayout(Device->GetDevice(), m_pipelineLayout, nullptr);
		LOG_TRACE_VK("Destroy pipeline...");
		vkDestroyPipeline(Device->GetDevice(), m_graphicPipeline, nullptr);
	}

	void PipeLine::createPipeLine()
	{
		LOG_TRACE_VK("Create pipeline layout...");
		//////////////动态管线功能//////////////////

		auto vertextShaderCode = Utils::readFile("./cache/simple_shader.vert.spv");
		auto fragmentShaderCode = Utils::readFile("./cache/simple_shader.frag.spv");
		VkShaderModule vertextShader = CreateShaderModule(vertextShaderCode);
		VkShaderModule fragmentShader = CreateShaderModule(fragmentShaderCode);

		VkPipelineShaderStageCreateInfo vertexStage{};
		vertexStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertexStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertexStage.module = vertextShader;
		vertexStage.pName = "main";
		VkPipelineShaderStageCreateInfo fragmentStage{};
		fragmentStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragmentStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragmentStage.module = fragmentShader;
		fragmentStage.pName = "main";
		std::array<VkPipelineShaderStageCreateInfo, 2> shaderStageInfo = { vertexStage, fragmentStage };

		/////////////固定管线功能/////////////////////

		auto bindingDescription = VertexInput::getBindDescription();
		auto attributionDescription = VertexInput::getAttributeDescription();

		VkPipelineVertexInputStateCreateInfo vertexInputInfo{};//顶点输入阶段
		vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInputInfo.vertexBindingDescriptionCount = 1;
		vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;  // Optional
		vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributionDescription.size());
		vertexInputInfo.pVertexAttributeDescriptions = attributionDescription.data();  // Optional

		VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};//输入组装器
		assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		assemblyInfo.primitiveRestartEnable = VK_FALSE;//图元重启，三角形的顶点是否会有顶点共用

		VkViewport viewport{};//视口大小
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(Swap_chain->getExtent().width);
		viewport.height = static_cast<float>(Swap_chain->getExtent().height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		VkRect2D scissor{};//画面裁剪
		scissor.offset = { 0, 0 };
		scissor.extent = Swap_chain->getExtent();
		VkPipelineViewportStateCreateInfo viewportInfo{};//视口阶段
		viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportInfo.viewportCount = 1;
		viewportInfo.pViewports = &viewport;
		viewportInfo.scissorCount = 1;
		viewportInfo.pScissors = &scissor;

		VkPipelineRasterizationStateCreateInfo rasterizationInfo{};//光栅化阶段
		rasterizationInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizationInfo.depthClampEnable = VK_FALSE;
		rasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
		rasterizationInfo.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizationInfo.lineWidth = 1.0f;//如果需要调整需要物理设备支持wideLines功能
		rasterizationInfo.cullMode = VK_CULL_MODE_NONE;//设置图元正反面剔除模式
		rasterizationInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;//设置图元的顶点的环绕顺序作为正面
		rasterizationInfo.depthBiasEnable = VK_FALSE;
		rasterizationInfo.depthBiasConstantFactor = 0.0f;  // Optional
		rasterizationInfo.depthBiasClamp = 0.0f;           // Optional
		rasterizationInfo.depthBiasSlopeFactor = 0.0f;     // Optional

		VkPipelineMultisampleStateCreateInfo multisampleInfo{};//多重采样阶段,用于图形边缘抗锯齿
		multisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampleInfo.sampleShadingEnable = VK_FALSE;
		multisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		multisampleInfo.minSampleShading = 1.0f;           // Optional
		multisampleInfo.pSampleMask = nullptr;             // Optional
		multisampleInfo.alphaToCoverageEnable = VK_FALSE;  // Optional
		multisampleInfo.alphaToOneEnable = VK_FALSE;       // Optional

		VkPipelineDepthStencilStateCreateInfo depthSencilInfo{};//深度缓冲与模板缓冲阶段，决定图形是否看得见，此处暂时不设置

		VkPipelineColorBlendAttachmentState colorBlendAttachmentInfo{};//颜色附件混合阶段，当不使用全局颜色混合阶段时，将使用该结构体的设置混合
		colorBlendAttachmentInfo.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT;
		colorBlendAttachmentInfo.blendEnable = VK_FALSE;//决定是否开启颜色混合阶段
		colorBlendAttachmentInfo.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;   // Optional
		colorBlendAttachmentInfo.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;  // Optional
		colorBlendAttachmentInfo.colorBlendOp = VK_BLEND_OP_ADD;              // Optional
		colorBlendAttachmentInfo.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;   // Optional
		colorBlendAttachmentInfo.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;  // Optional
		colorBlendAttachmentInfo.alphaBlendOp = VK_BLEND_OP_ADD;              // Optional

		/*
		* 上述结构体的伪代码：
		* if(blendEnable)
		* {
		*	finalColor.rgb = (srcColorBlendFactor * newColor.rgb) <colorBlendOp> (dstColorBlendFactor * oldColor.rgb);
		*	finalColor.a = (srcAlphaBlendFactor * newColor.a) <alphaBlendOp> (dstAlphaBlendFactor * oldColor.a);
		* }
		* else
		* {
		*	finalColor = newColor;
		* }
		* finalColor = finalColor & colorWriteMask;
		*/

		VkPipelineColorBlendStateCreateInfo colorBlendInfo{};//颜色混合阶段，用于全局
		colorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlendInfo.logicOpEnable = VK_FALSE;//是否使用全局逻辑运算
		colorBlendInfo.logicOp = VK_LOGIC_OP_COPY;  //逻辑运算设置
		colorBlendInfo.attachmentCount = 1;
		colorBlendInfo.pAttachments = &colorBlendAttachmentInfo;
		colorBlendInfo.blendConstants[0] = 0.0f;  // Optional
		colorBlendInfo.blendConstants[1] = 0.0f;  // Optional
		colorBlendInfo.blendConstants[2] = 0.0f;  // Optional
		colorBlendInfo.blendConstants[3] = 0.0f;  // Optional

		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};//管线布局阶段
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 0;
		pipelineLayoutInfo.pSetLayouts = nullptr;
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pPushConstantRanges = nullptr;

		if (vkCreatePipelineLayout(Device->GetDevice(), &pipelineLayoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create pipeline layout!");
		}

		LOG_TRACE_VK("Create pipeLine and pipeLine cache...");

		std::vector<VkDynamicState> dynamicStates = {
			VK_DYNAMIC_STATE_VIEWPORT,
			VK_DYNAMIC_STATE_SCISSOR
		};
		VkPipelineDynamicStateCreateInfo dynamicInfo{};//动态阶段信息
		dynamicInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
		dynamicInfo.pDynamicStates = dynamicStates.data();

		VkGraphicsPipelineCreateInfo pipelineInfo = {};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipelineInfo.stageCount = static_cast<uint32_t>(shaderStageInfo.size());
		pipelineInfo.pStages = shaderStageInfo.data();
		pipelineInfo.pVertexInputState = &vertexInputInfo;
		pipelineInfo.pInputAssemblyState = &assemblyInfo;
		pipelineInfo.pViewportState = &viewportInfo;
		pipelineInfo.pRasterizationState = &rasterizationInfo;
		pipelineInfo.pMultisampleState = &multisampleInfo;
		pipelineInfo.pDepthStencilState = &depthSencilInfo;
		pipelineInfo.pColorBlendState = &colorBlendInfo;
		pipelineInfo.pDynamicState = &dynamicInfo;
		pipelineInfo.layout = m_pipelineLayout;
		pipelineInfo.renderPass = Swap_chain->getRenderPass();
		pipelineInfo.subpass = 0;
		pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;

		std::vector<char> pipeLineCacheData(0);
		VkPipelineCacheCreateInfo cacheInfo{};
		cacheInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
		VkPipelineCache pipeLineCahce = VK_NULL_HANDLE;//管线缓存
		if (std::filesystem::exists(pipeLineCacheDirectory))//管线缓存文件存在就读取内容
		{
			pipeLineCacheData = Utils::readFile(pipeLineCacheDirectory);
			cacheInfo.initialDataSize = pipeLineCacheData.size();
			cacheInfo.pInitialData = pipeLineCacheData.data();
		}
		if (vkCreatePipelineCache(Device->GetDevice(), &cacheInfo, nullptr, &pipeLineCahce) == VK_SUCCESS)
		{
			if (vkCreateGraphicsPipelines(Device->GetDevice(), pipeLineCahce, 1, &pipelineInfo, nullptr, &m_graphicPipeline) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create graphic pipeline!");
			}
			//更新并保存新缓存

			size_t cahceSize = 0;
			vkGetPipelineCacheData(Device->GetDevice(), pipeLineCahce, &cahceSize, nullptr);
			std::vector<char> cahceNewData(cahceSize);
			vkGetPipelineCacheData(Device->GetDevice(), pipeLineCahce, &cahceSize, cahceNewData.data());
			Utils::writeFile(pipeLineCacheDirectory, cahceNewData, cahceSize);
			vkDestroyPipelineCache(Device->GetDevice(), pipeLineCahce, nullptr);
		}
		else
		{
			LOG_ERROR_VK("Faild to create pipeLine cache! Create pipeLine in direct");
			if (vkCreateGraphicsPipelines(Device->GetDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_graphicPipeline) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create graphic pipeline!");
			}
		}
		vkDestroyShaderModule(Device->GetDevice(), vertextShader, nullptr);
		vkDestroyShaderModule(Device->GetDevice(), fragmentShader, nullptr);
	}

	VkShaderModule PipeLine::CreateShaderModule(const std::vector<char>& code)
	{
		VkShaderModule shaderModule = VK_NULL_HANDLE;
		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		VkResult result = vkCreateShaderModule(Device->GetDevice(), &createInfo, nullptr, &shaderModule);
		if (result != VK_SUCCESS) {
			switch (result)
			{
			case VK_ERROR_OUT_OF_HOST_MEMORY:
				LOG_ERROR_VK("Creating shader module with low CPU memory!");
				break;
			case VK_ERROR_OUT_OF_DEVICE_MEMORY:
				LOG_ERROR_VK("Creating shader module with low GPU memory!");
				break;
			default:
				LOG_ERROR_VK("Unknow issual with creating shader module?");
				break;
			}
			throw std::runtime_error("failed to create shader module");
		}
		return shaderModule;
	}

	VertexBuffer::VertexBuffer(GraphicDevice& device, const std::vector<VertexInput>& data)
		:Device(&device)
	{
		LOG_TRACE_VK("Create vertex buffer...");
		VkDeviceSize size = sizeof(VertexInput) * data.size();
		VkBufferUsageFlags temproray_usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
		VkMemoryPropertyFlags temprorary_properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		VkBuffer temproray = VK_NULL_HANDLE;//暂存缓冲区
		VkDeviceMemory temprorayMemory = VK_NULL_HANDLE;//用于存储临时数据

		Device->CreateBuffer(size, temproray_usage, temprorary_properties, temproray, temprorayMemory);

		void* addressData;
		vkMapMemory(Device->GetDevice(), temprorayMemory, 0, size, 0, &addressData);//缓冲区数据访问映射，获取映射地址
		memcpy(addressData, data.data(), (size_t)size);
		vkUnmapMemory(Device->GetDevice(), temprorayMemory);//关闭映射入口

		VkMemoryPropertyFlags vertex_property = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
		Device->CreateBuffer(size, vertex_property, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_vertexBuffer, m_vertexMemory);
		Device->CopyBuffer(temproray, m_vertexBuffer, size);

		vkDestroyBuffer(Device->GetDevice(), temproray, nullptr);
		vkFreeMemory(Device->GetDevice(), temprorayMemory, nullptr);
	}

	VertexBuffer::~VertexBuffer()
	{
		LOG_TRACE_VK("Destroy vertex buffer...");
		vkFreeMemory(Device->GetDevice(), m_vertexMemory, nullptr);
		vkDestroyBuffer(Device->GetDevice(), m_vertexBuffer, nullptr);
	}

	IndexBuffer::IndexBuffer(GraphicDevice& device, const std::vector<uint32_t>& data)
		:Device(&device)
	{
		LOG_TRACE_VK("Create indecies buffer...");
		m_IndexCount = data.size();
		VkDeviceSize size = sizeof(VertexInput) * m_IndexCount;
		VkBufferUsageFlags temproray_usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
		VkMemoryPropertyFlags temprorary_properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		VkBuffer temproray = VK_NULL_HANDLE;//暂存缓冲区
		VkDeviceMemory temprorayMemory = VK_NULL_HANDLE;//用于存储临时数据

		Device->CreateBuffer(size, temproray_usage, temprorary_properties, temproray, temprorayMemory);

		void* addressData;
		vkMapMemory(Device->GetDevice(), temprorayMemory, 0, size, 0, &addressData);//缓冲区数据访问映射，获取映射地址
		memcpy(addressData, data.data(), (size_t)size);
		vkUnmapMemory(Device->GetDevice(), temprorayMemory);//关闭映射入口

		VkMemoryPropertyFlags index_property = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
		Device->CreateBuffer(size, index_property, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_indexBuffer, m_indexMemory);
		Device->CopyBuffer(temproray, m_indexBuffer, size);

		vkDestroyBuffer(Device->GetDevice(), temproray, nullptr);
		vkFreeMemory(Device->GetDevice(), temprorayMemory, nullptr);
	}

	IndexBuffer::~IndexBuffer()
	{
		LOG_TRACE_VK("Destroy indecies buffer...");
		vkFreeMemory(Device->GetDevice(), m_indexMemory, nullptr);
		vkDestroyBuffer(Device->GetDevice(), m_indexBuffer, nullptr);
	}

}