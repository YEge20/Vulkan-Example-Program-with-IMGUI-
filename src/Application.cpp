#include "Application.h"
#include <stdexcept>
#include <array>

Application::Application()
{
}
Application::~Application()
{
}
void Application::run()
{
	while (!m_window.shouldClose())
	{
		double time = EVE::TimeStep::GetTime();
		m_timeStep = (float)(time - m_LastTime);
		m_LastTime = time;
		m_window.pollEvent();
		drawFrame();
	}
	vkDeviceWaitIdle(m_gpu_device.GetDevice());
}

void Application::drawFrame()
{
	VkFence flight_fence = m_swapchain.getFlightFence(m_currentIndex);
	VkSemaphore available_semaphore = m_swapchain.getImageAvailableSemaphore(m_currentIndex);
	vkWaitForFences(m_gpu_device.GetDevice(), 1, &flight_fence, VK_TRUE, UINT64_MAX);
	uint32_t imageIndex;
	VkResult result_next = vkAcquireNextImageKHR(m_gpu_device.GetDevice(), m_swapchain.getSwapChain(), UINT64_MAX, available_semaphore, VK_NULL_HANDLE, &imageIndex);
	if (result_next == VK_ERROR_OUT_OF_DATE_KHR || result_next == VK_SUBOPTIMAL_KHR)
	{
		auto size = m_window.GetExtent_FB();
		m_swapchain.recreateSwapchain(size.width, size.height);
		return;
	}
	else if (result_next != VK_SUCCESS)
		throw std::runtime_error("Failed to acquire next swap chain image!");
	vkResetFences(m_gpu_device.GetDevice(), 1, &flight_fence);

	vkResetCommandBuffer(m_commandBuffer.GetBuffer().at(m_currentIndex), 0);
	VKE::GraphicCommandFunction::recordCommandBuffer(imageIndex, m_currentIndex, m_commandBuffer, m_swapchain, m_pipeline, m_VertexBuffer);
	VKE::GraphicCommandFunction::submitCommandToQueue(m_currentIndex, m_commandBuffer, m_swapchain, m_gpu_device);

	VkSemaphore renderFinish_semaphore = m_swapchain.getRenderFinishedSemaphore(m_currentIndex);

	VkSemaphore signalSemaphore[] = { renderFinish_semaphore };
	VkSwapchainKHR swapchain[] = { m_swapchain.getSwapChain() };
	VkPresentInfoKHR presentinfo{};
	presentinfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentinfo.waitSemaphoreCount = 1;
	presentinfo.pWaitSemaphores = signalSemaphore;
	presentinfo.swapchainCount = 1;
	presentinfo.pSwapchains = swapchain;
	presentinfo.pImageIndices = &imageIndex;
	presentinfo.pResults = nullptr;
	VkResult result_present = vkQueuePresentKHR(m_gpu_device.GetPresentQueue(), &presentinfo);
	if (result_present == VK_ERROR_OUT_OF_DATE_KHR || result_present == VK_SUBOPTIMAL_KHR || m_window.m_data.is_changedWindowSize)
	{
		auto size = m_window.GetExtent_FB();
		m_swapchain.recreateSwapchain(size.width, size.height);
		m_window.m_data.is_changedWindowSize = false;
	}
	else if (result_present != VK_SUCCESS)
		throw std::runtime_error("Failed to present next swap chain image!");

	m_currentIndex = (m_currentIndex + 1) % m_swapchain.getFrameBufferCount();
}
