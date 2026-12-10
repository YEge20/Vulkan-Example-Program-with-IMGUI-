#pragma once
#include "SwapChain.h"
#include "PipeLine.h"
namespace VKE {
	//交换链帧缓冲的绘制命令缓冲，用于将绘制所需的命令预先记录制好然后一次性上传到GPU队列执行
	class GraphicDrawCommandBuffer
	{
	public:
		GraphicDrawCommandBuffer(GraphicDevice& device, SwapChain& swapchain);
		~GraphicDrawCommandBuffer();

		VkCommandBuffer& GetBuffer(size_t index) { return m_commandBuffer.at(index); }
	private:
		GraphicDevice* Device = nullptr;
		SwapChain* swapChain = nullptr;
		std::vector<VkCommandBuffer> m_commandBuffer;
	};
	//管线组件，用于管线的动态阶段的部署
	struct PipeLineComponents
	{
		PipeLine* pipeLine = nullptr;
		VertexBuffer* vertexBuffer = nullptr;
		IndexBuffer* indexBuffer = nullptr;
	};
	//GPU命令执行函数静态方法类
	class GraphicCommandFunction
	{
	public:
		//记录绘制命令
		static void recordDrawCommandBuffer(
			uint32_t imageIndex,
			uint32_t currentIndex,
			GraphicDrawCommandBuffer& recordCommandBuffer,
			SwapChain& swapChain,
			PipeLineComponents& component);
		//提交绘制命令到队列
		static void submitDrawCommandToQueue(
			uint32_t inageIndex,
			uint32_t currentIndex,
			GraphicDrawCommandBuffer& recordCommandBuffer,
			SwapChain& swapChain, 
			GraphicDevice& device);
		//开始命令记录
		static void beginCommandBuffer(VkCommandBuffer& readyCommandBuffer, VkCommandBufferUsageFlags flags);
		//结束命令记录
		static void endCommandBuffer(VkCommandBuffer& readyCommandBuffer);
	};
}