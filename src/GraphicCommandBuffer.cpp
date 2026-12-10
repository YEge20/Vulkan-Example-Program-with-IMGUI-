#include "GraphicCommandBuffer.h"
#include "Logger.h"
#include <stdexcept>
#include <backends/imgui_impl_vulkan.h>

namespace VKE {
	void GraphicCommandFunction::recordDrawCommandBuffer(uint32_t imageIndex, uint32_t currentIndex, GraphicDrawCommandBuffer& recordCommandBuffer, SwapChain& swapChain, PipeLineComponents& pipeLineComponents)
	{
		VkClearValue value = { {{0.0f,0.0f,0.0f,1.0f}} };
		VkRenderPassBeginInfo passBeginInfo{};
		VkExtent2D viewportExtent = swapChain.getExtent();
		passBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		passBeginInfo.framebuffer = swapChain.getFrameBuffers().at(imageIndex);
		passBeginInfo.clearValueCount = 1;
		passBeginInfo.pClearValues = &value;
		passBeginInfo.renderPass = swapChain.getRenderPass();
		passBeginInfo.renderArea.offset = { 0,0 };
		passBeginInfo.renderArea.extent = swapChain.getExtent();
		vkCmdBeginRenderPass(recordCommandBuffer.GetBuffer(currentIndex), &passBeginInfo, VK_SUBPASS_CONTENTS_INLINE);//正式开始记录渲染通道命令
		
		vkCmdBindPipeline(recordCommandBuffer.GetBuffer(currentIndex), VK_PIPELINE_BIND_POINT_GRAPHICS, pipeLineComponents.pipeLine->GetPipeLine());//绑定对应的管线
		
		VkBuffer vb[] = { pipeLineComponents.vertexBuffer->GetBuffer() };
		VkDeviceSize offs[] = { 0 };
		vkCmdBindVertexBuffers(recordCommandBuffer.GetBuffer(currentIndex), 0, 1, vb, offs);//绑定对应的顶点缓冲区
		vkCmdBindIndexBuffer(recordCommandBuffer.GetBuffer(currentIndex), pipeLineComponents.indexBuffer->GetBuffer(), 0, VK_INDEX_TYPE_UINT32);

		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(viewportExtent.width);
		viewport.height = static_cast<float>(viewportExtent.height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(recordCommandBuffer.GetBuffer(currentIndex), 0, 1, &viewport);//调整视口的大小

		VkRect2D scissor{};
		scissor.offset = { 0,0 };
		scissor.extent = swapChain.getExtent();
		vkCmdSetScissor(recordCommandBuffer.GetBuffer(currentIndex), 0, 1, &scissor);//调整裁剪区域大小

		vkCmdDrawIndexed(recordCommandBuffer.GetBuffer(currentIndex), pipeLineComponents.indexBuffer->GetCount(), 1, 0, 0, 0);//绘制图形，目前着色器硬编码三个顶点，只画一次

		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), recordCommandBuffer.GetBuffer(currentIndex));//绘制ImGui窗口
		
		vkCmdEndRenderPass(recordCommandBuffer.GetBuffer(currentIndex));//结束录制命令
	}
	void GraphicCommandFunction::submitDrawCommandToQueue(uint32_t imageIndex, uint32_t currentIndex, GraphicDrawCommandBuffer& recordCommandBuffer, SwapChain& swapChain, GraphicDevice& device)
	{
		VkCommandBuffer commandBuffer = recordCommandBuffer.GetBuffer(currentIndex);
		VkFence flightFence = swapChain.getFlightFence();
		VkSemaphore waitSemaphore[] = { swapChain.getImageAvailableSemaphore() };
		VkSemaphore signalSemaphore[] = { swapChain.getRenderFinishedSemaphore(imageIndex)};
		VkPipelineStageFlags waitPipelineStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = waitSemaphore;
		submitInfo.pWaitDstStageMask = waitPipelineStages;
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores = signalSemaphore;

		if (vkQueueSubmit(device.GetGraphicQueue(), 1, &submitInfo, flightFence) != VK_SUCCESS)//提交命令缓冲立即执行命令
			throw std::runtime_error("Failed to submit queue!");
	}
	void GraphicCommandFunction::beginCommandBuffer(VkCommandBuffer& readyCommandBuffer, VkCommandBufferUsageFlags flags)
	{
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = flags;
		beginInfo.pInheritanceInfo = nullptr;
		if (vkBeginCommandBuffer(readyCommandBuffer, &beginInfo) != VK_SUCCESS)
			throw std::runtime_error("Failed to begin command buffer!");
	}
	void GraphicCommandFunction::endCommandBuffer(VkCommandBuffer& readyCommandBuffer)
	{
		if (vkEndCommandBuffer(readyCommandBuffer) != VK_SUCCESS)
			throw std::runtime_error("Failed to end command buffer!");
	}

	GraphicDrawCommandBuffer::GraphicDrawCommandBuffer(GraphicDevice& device, SwapChain& swapchain)
		:Device(&device),swapChain(&swapchain)
	{
		LOG_TRACE_VK("Create command buffer...");
		uint32_t count = swapChain->getMaxFlightFrameCount();
		m_commandBuffer.resize(count);
		VkCommandBufferAllocateInfo bufferInfo{};
		bufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		bufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		bufferInfo.commandBufferCount = count;
		bufferInfo.commandPool = Device->GetCommandPool();

		if (vkAllocateCommandBuffers(Device->GetDevice(), &bufferInfo, m_commandBuffer.data()) != VK_SUCCESS)
			throw std::runtime_error("Failed to create command buffer!");
	}
	GraphicDrawCommandBuffer::~GraphicDrawCommandBuffer(){}
}