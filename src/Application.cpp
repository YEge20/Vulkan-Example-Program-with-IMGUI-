#include "Application.h"
#include <stdexcept>
#include <array>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>
#include "Logger.h"

static void check_vk_result(VkResult err)
{
	if (err == 0)
		return;
	LOG_INFO("** imgui_vk_error_code:{0} **",err);
}

Application::Application()
{
	CreateImguiDescriptorPool();

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

	// Setup Dear ImGui style
	ImGui::StyleColorsDark();

	// Setup Platform/Renderer backends
	ImGui_ImplGlfw_InitForVulkan(m_window.getGLFWWindow(), true);
	ImGui_ImplVulkan_InitInfo init_info = {};
	init_info.Instance = m_gpu_device.GetInstance();
	init_info.PhysicalDevice = m_gpu_device.GetPhyicalDevice();
	init_info.Device = m_gpu_device.GetDevice();
	init_info.QueueFamily = m_gpu_device.GetQueueFamilyIndex().graphicQueueFamily.value();
	init_info.Queue = m_gpu_device.GetGraphicQueue();
	init_info.PipelineCache = VK_NULL_HANDLE;
	init_info.DescriptorPool = m_ImguiVkDescriptorPool;
	init_info.RenderPass = m_swapchain.getRenderPass();
	init_info.Subpass = 0;
	init_info.MinImageCount = m_swapchain.getFrameBufferCount() - 1;
	init_info.ImageCount = m_swapchain.getFrameBufferCount();
	init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	init_info.Allocator = nullptr;
	init_info.CheckVkResultFn = check_vk_result;
	ImGui_ImplVulkan_Init(&init_info);
}
Application::~Application(){}

void Application::run()
{
	while (!m_window.shouldClose())
	{
		double time = EVE::TimeStep::GetTime();
		m_timeStep = (float)(time - m_LastTime);
		m_LastTime = time;
		m_window.pollEvent();
		ResizeSwapchain();

		ImGui_ImplGlfw_NewFrame();
		ImGui_ImplVulkan_NewFrame();
		ImGui::NewFrame();

		// Show the big demo window (Most of the sample code is in ImGui::ShowDemoWindow()! You can browse its code to learn more about Dear ImGui!).
		if (m_show_demo)
			ImGui::ShowDemoWindow(&m_show_demo);

		// Upload imgui render data pack
		ImGui::Render();

		drawFrame();
	}
	vkDeviceWaitIdle(m_gpu_device.GetDevice());

	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	vkDestroyDescriptorPool(m_gpu_device.GetDevice(), m_ImguiVkDescriptorPool, nullptr);
}

void Application::drawFrame()
{
	VkFence flight_fence = m_swapchain.getFlightFence(m_currentIndex);
	VkSemaphore available_semaphore = m_swapchain.getImageAvailableSemaphore(m_currentIndex);
	vkWaitForFences(m_gpu_device.GetDevice(), 1, &flight_fence, VK_TRUE, UINT64_MAX);//等待当前的飞行帧，直到当前的飞行帧渲染完成
	vkResetFences(m_gpu_device.GetDevice(), 1, &flight_fence);
	uint32_t imageIndex;
	VkResult result_next = vkAcquireNextImageKHR(m_gpu_device.GetDevice(), m_swapchain.getSwapChain(), UINT64_MAX, available_semaphore, VK_NULL_HANDLE, &imageIndex);
	if (result_next == VK_ERROR_OUT_OF_DATE_KHR || result_next == VK_SUBOPTIMAL_KHR)
		return;
	else if (result_next != VK_SUCCESS)
		throw std::runtime_error("Failed to acquire next swap chain image!");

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
		return;
	else if (result_present != VK_SUCCESS)
		throw std::runtime_error("Failed to present next swap chain image!");

	m_currentIndex = (m_currentIndex + 1) % m_swapchain.getFrameBufferCount();
}

void Application::ResizeSwapchain()
{
	if (m_window.m_data.is_changedWindowSize)
	{
		auto size = m_window.GetExtent_FB();
		m_swapchain.recreateSwapchain(size.width, size.height);
		m_window.m_data.is_changedWindowSize = false;
	}
}

void Application::CreateImguiDescriptorPool()
{
	LOG_TRACE("Create imgui vulkan discriptor pool...");
	VkDescriptorPoolSize pool_sizes[] =
	{
		{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 },
	};
	VkDescriptorPoolCreateInfo pool_info = {};
	pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	pool_info.maxSets = 1;
	pool_info.poolSizeCount = (uint32_t)IM_ARRAYSIZE(pool_sizes);
	pool_info.pPoolSizes = pool_sizes;
	if (vkCreateDescriptorPool(m_gpu_device.GetDevice(), &pool_info, nullptr, &m_ImguiVkDescriptorPool) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create imgui vulkan discriptor pool!");
	}
}
