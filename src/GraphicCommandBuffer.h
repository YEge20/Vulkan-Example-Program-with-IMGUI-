#pragma once
#include "SwapChain.h"
#include "PipeLine.h"
namespace VKE {
	//GPU命令操作记录缓冲，将命令预先记录制好然后一次性上传到GPU队列执行
	class GraphicCommandBuffer
	{
	public:
		GraphicCommandBuffer(GraphicDevice& device, SwapChain& swapchain);
		~GraphicCommandBuffer();

		std::vector<VkCommandBuffer>& GetBuffer() { return m_commandBuffer; }
	private:
		GraphicDevice* Device = nullptr;
		SwapChain* swapChain = nullptr;
		std::vector<VkCommandBuffer> m_commandBuffer;
	};

	class GraphicCommandFunction
	{
	public:
		//记录命令
		static void recordCommandBuffer(
			uint32_t imageIndex,
			uint32_t currentIndex,
			GraphicCommandBuffer& recordCommandBuffer,
			SwapChain& swapChain,
			PipeLine& pipeLine, 
			VertexBuffer& buffer);
		//提交命令到队列
		static void submitCommandToQueue(
			uint32_t currentIndex,
			GraphicCommandBuffer& recordCommandBuffer, 
			SwapChain& swapChain, 
			GraphicDevice& device);
	private:
		static void beginCommandBuffer(VkCommandBuffer& readyCommandBuffer, VkCommandBufferUsageFlags flags);//开始命令记录
		static void endCommandBuffer(VkCommandBuffer& readyCommandBuffer);//结束命令记录
	};
}