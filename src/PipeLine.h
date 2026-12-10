#pragma once
#include "GraphicDevice.h"
#include "SwapChain.h"
#include <glm.hpp>
#include <array>

namespace VKE {
	//图形管线缓存路径
	const std::string pipeLineCacheDirectory = "./cache/pipeLineConfig.bin";
	
	//顶点数据输入
	struct VertexInput
	{
		glm::vec3 Position;
		glm::vec4 Color;
		//获取顶点输入绑定点描述
		static VkVertexInputBindingDescription getBindDescription()
		{
			VkVertexInputBindingDescription bindingDescription{};
			bindingDescription.binding = 0;
			bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
			bindingDescription.stride = sizeof(VertexInput);

			return bindingDescription;
		}
		//获取顶点属性描述
		static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescription()
		{
			std::array<VkVertexInputAttributeDescription, 2> attributeDescription{};
			attributeDescription[0].binding = 0;
			attributeDescription[0].format = VK_FORMAT_R32G32B32_SFLOAT;
			attributeDescription[0].location = 0;
			attributeDescription[0].offset = offsetof(VertexInput, Position);

			attributeDescription[1].binding = 0;
			attributeDescription[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
			attributeDescription[1].location = 1;
			attributeDescription[1].offset = offsetof(VertexInput, Color);

			return attributeDescription;
		}
	};

	//顶点缓冲,用于上传顶点数据
	class VertexBuffer
	{
	public:
		VertexBuffer(GraphicDevice& device, const std::vector<VertexInput>& data);
		~VertexBuffer();
		VkBuffer GetBuffer() const { return m_vertexBuffer; }
	private:
		GraphicDevice* Device = nullptr;
		VkBuffer m_vertexBuffer = VK_NULL_HANDLE;//顶点缓冲区
		VkDeviceMemory m_vertexMemory = VK_NULL_HANDLE;//存储顶点数据
	};

	//索引缓冲区，用于控制顶点缓冲区中的顶点绘制顺序
	class IndexBuffer
	{
	public:
		IndexBuffer(GraphicDevice& device, const std::vector<uint32_t>& data);
		~IndexBuffer();
		VkBuffer GetBuffer() const { return m_indexBuffer; }
		uint32_t GetCount() const { return m_IndexCount; }
	private:
		GraphicDevice* Device = nullptr;
		VkBuffer m_indexBuffer = VK_NULL_HANDLE;//顶点缓冲区
		VkDeviceMemory m_indexMemory = VK_NULL_HANDLE;//存储顶点数据
		uint32_t m_IndexCount = 0;
	};

	//图形管线
	class PipeLine {
	public:
		PipeLine(GraphicDevice& device, SwapChain& swap_chain);
		~PipeLine();

		PipeLine(const PipeLine&) = delete;
		void operator=(const PipeLine&) = delete;
		VkPipeline GetPipeLine() const { return m_graphicPipeline; }
	private:
		void createPipeLine();
		
		//helper function:
		
		VkShaderModule CreateShaderModule(const std::vector<char>& code);
	private:
		GraphicDevice* Device;
		SwapChain* Swap_chain;
		VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;//管线布局句柄，负责资源集与管线的绑定
		VkPipeline m_graphicPipeline = VK_NULL_HANDLE;//管线句柄
	};
}