#include "Application.h"
#include <stdexcept>
#include <array>

Application::Application()
{
	createPipelineLayout();
	createPipeline();
	createCommandBuffers();
}
Application::~Application()
{
	vkDestroyPipelineLayout(m_gpu_device.getVkDevice(), m_pipeline_layout, nullptr);
}
void Application::run()
{
	while (!m_window.shouldClose())
	{
		double time = EVE::TimeStep::GetTime();
		m_timeStep = (float)(time - m_LastTime);
		m_LastTime = time;
		drawFrame();
		m_window.pollEvent();
	}
	vkDeviceWaitIdle(m_gpu_device.getVkDevice());
}

void Application::createPipelineLayout()
{
	VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.setLayoutCount = 0;
	pipelineLayoutInfo.pSetLayouts = nullptr;
	pipelineLayoutInfo.pushConstantRangeCount = 0;
	pipelineLayoutInfo.pPushConstantRanges = nullptr;
	if (vkCreatePipelineLayout(m_gpu_device.getVkDevice(), &pipelineLayoutInfo, nullptr, &m_pipeline_layout) !=
		VK_SUCCESS) {
		throw std::runtime_error("failed to create pipeline layout!");
	}
}

void Application::createPipeline()
{
	VKE::PipelineConfigInfo pipelineConfig{};
	pipelineConfig = VKE::GraphicPipeline::defaultPipelineConfigInfo(m_Swapchain.width(),m_Swapchain.height());
	pipelineConfig.renderPass = m_Swapchain.getRenderPass();
	pipelineConfig.pipelineLayout = m_pipeline_layout;
	m_gpu_pipeline = std::make_unique<VKE::GraphicPipeline>(
		m_gpu_device,
		"./src_glsl/simple_shader.vert.spv",
		"./src_glsl/simple_shader.frag.spv",
		pipelineConfig);
}

void Application::createCommandBuffers()
{
	m_commandBuffers.resize(m_Swapchain.imageCount());

	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandPool = m_gpu_device.getVkCommandPool();
	allocInfo.commandBufferCount = static_cast<uint32_t>(m_commandBuffers.size());

	if (vkAllocateCommandBuffers(m_gpu_device.getVkDevice(), &allocInfo, m_commandBuffers.data()) !=
		VK_SUCCESS) {
		throw std::runtime_error("failed to allocate command buffers!");
	}

	for (int i = 0; i < m_commandBuffers.size(); i++) {
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

		if (vkBeginCommandBuffer(m_commandBuffers[i], &beginInfo) != VK_SUCCESS) {
			throw std::runtime_error("failed to begin recording command buffer!");
		}

		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = m_Swapchain.getRenderPass();
		renderPassInfo.framebuffer = m_Swapchain.getFrameBuffer(i);

		renderPassInfo.renderArea.offset = { 0, 0 };
		renderPassInfo.renderArea.extent = m_Swapchain.getSwapChainExtent();

		std::array<VkClearValue, 2> clearValues{};
		clearValues[0].color = { 0.01f, 0.01f, 0.01f, 1.0f };
		clearValues[1].depthStencil = { 1.0f, 0 };
		renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
		renderPassInfo.pClearValues = clearValues.data();

		vkCmdBeginRenderPass(m_commandBuffers[i], &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
		m_gpu_pipeline->bind(m_commandBuffers[i]);
		vkCmdDraw(m_commandBuffers[i], 3, 1, 0, 0);
		vkCmdEndRenderPass(m_commandBuffers[i]);

		if (vkEndCommandBuffer(m_commandBuffers[i]) != VK_SUCCESS) {
			throw std::runtime_error("failed to record command buffer!");
		}
	}
}

void Application::drawFrame()
{
	uint32_t imageIndex;
	auto result = m_Swapchain.acquireNextImage(&imageIndex);
	if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
		throw std::runtime_error("failed to acquire swap chain image!");
	}

	result = m_Swapchain.submitCommandBuffers(&m_commandBuffers[imageIndex], &imageIndex);
	if (result != VK_SUCCESS) {
		throw std::runtime_error("failed to present swap chain image!");
	}

}
