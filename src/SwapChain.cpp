#include "SwapChain.h"
#include "Logger.h"
#include <GLFW/glfw3.h>
#include <array>

namespace VKE {
	SwapChain::SwapChain(GraphicDevice& device)
		:Device(&device)
	{
		createSwapChain();
		CreateImageViews();
		createRenderPass();
		createFrameBuffers();
		createSynicObject();
	}
	SwapChain::~SwapChain()
	{
		LOG_TRACE_VK("Destroy synic object...");
		for (uint32_t index = 0; index < m_FrameCount; index++)
		{
			vkDestroySemaphore(Device->GetDevice(), m_imageAvailableSemaphore[index], nullptr);
			vkDestroySemaphore(Device->GetDevice(), m_renderFinishedSemaphore[index], nullptr);
			vkDestroyFence(Device->GetDevice(), m_inFlightFence[index], nullptr);
		}
		LOG_TRACE_VK("Destroy frame buffers...");
		for (auto& item : m_swapChainFramebuffers)
			vkDestroyFramebuffer(Device->GetDevice(), item, nullptr);
		LOG_TRACE_VK("Destroy renderPass...");
		vkDestroyRenderPass(Device->GetDevice(), m_renderPass, nullptr);
		LOG_TRACE_VK("Destroy swap chain image views...");
		for (auto& item : m_ImageViews)
			vkDestroyImageView(Device->GetDevice(), item, nullptr);
		LOG_TRACE_VK("Destroy swap chain...");
		vkDestroySwapchainKHR(Device->GetDevice(), m_SwapChain, nullptr);
	}
	uint32_t SwapChain::getMinImageCount()
	{
		SwapChainDetails details = Device->GetSwapchainDetails();
		return details.capabilities.minImageCount;
	}
	void SwapChain::recreateSwapchain(uint32_t width, uint32_t height)
	{
		while (width == 0 || height == 0)
		{
			int width = 0, height = 0;
			glfwGetFramebufferSize(Device->GetWindow()->getGLFWWindow(), &width, &height);
			if (width > 0 && height > 0)
				break;
			glfwWaitEvents();//如果接收到重新创建的交换链的尺寸为0x0，那就暂时在这里暂停
		}
		vkDeviceWaitIdle(Device->GetDevice());
		LOG_WARN_VK("Recreate swap chain!");

		for (auto& item : m_swapChainFramebuffers)
			vkDestroyFramebuffer(Device->GetDevice(), item, nullptr);
		for (auto& item : m_ImageViews)
			vkDestroyImageView(Device->GetDevice(), item, nullptr);
		vkDestroySwapchainKHR(Device->GetDevice(), m_SwapChain, nullptr);

		createSwapChain();
		CreateImageViews();
		createFrameBuffers();
	}
	void SwapChain::createSwapChain()
	{
		LOG_TRACE_VK("Create swap chain...");

		SwapChainDetails details = Device->GetSwapchainDetails();
		
		VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(details);
		VkPresentModeKHR presentMode = choosePresnetMode(details);
		VkExtent2D extent = chooseExtent2D(details);

		uint32_t plus = 0;
		if (presentMode == VK_PRESENT_MODE_MAILBOX_KHR)
			plus = 1;
		uint32_t imageCount = details.capabilities.minImageCount + plus;
		if (details.capabilities.maxImageCount > 0 && imageCount > details.capabilities.maxImageCount)
			imageCount = details.capabilities.maxImageCount;

		VkSwapchainCreateInfoKHR createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = Device->GetSurface();
		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = surfaceFormat.format;
		createInfo.imageColorSpace = surfaceFormat.colorSpace;
		createInfo.imageExtent = extent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		queueFamily indices = Device->GetQueueFamilyIndex();
		uint32_t queueFamilyIndices[] = { indices.graphicQueueFamily.value(), indices.presentQueueFamily.value() };
		if (indices.graphicQueueFamily.value() != indices.presentQueueFamily.value()) {
			createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			createInfo.queueFamilyIndexCount = 2;
			createInfo.pQueueFamilyIndices = queueFamilyIndices;
		}
		else {
			createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			createInfo.queueFamilyIndexCount = 0;
			createInfo.pQueueFamilyIndices = nullptr;
		}
		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		createInfo.preTransform = details.capabilities.currentTransform;
		createInfo.presentMode = presentMode;
		createInfo.clipped = VK_TRUE;
		createInfo.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(Device->GetDevice(), &createInfo, nullptr, &m_SwapChain) != VK_SUCCESS) {
			throw std::runtime_error("failed to create swap chain!");
		}

		GetSwapChainImages(m_SwapChainImages);
		m_SwapChainFormat = surfaceFormat.format;
		m_SwapChainExtent = extent;
		m_FrameCount = imageCount;
	}
	void SwapChain::GetSwapChainImages(std::vector<VkImage>& images)
	{
		uint32_t count = 0;
		vkGetSwapchainImagesKHR(Device->GetDevice(), m_SwapChain, &count, nullptr);
		if (count)
		{
			images.resize(count);
			vkGetSwapchainImagesKHR(Device->GetDevice(), m_SwapChain, &count, images.data());
		}
	}
	void SwapChain::CreateImageViews()
	{
		LOG_TRACE_VK("Create swap chain image views...");
		m_ImageViews.resize(m_FrameCount);
		for (size_t i = 0; i < m_FrameCount; i++) {
			VkImageViewCreateInfo viewInfo{};
			viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			viewInfo.image = m_SwapChainImages[i];
			viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			viewInfo.format = m_SwapChainFormat;
			viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
			viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
			viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
			viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
			viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			viewInfo.subresourceRange.baseMipLevel = 0;
			viewInfo.subresourceRange.levelCount = 1;
			viewInfo.subresourceRange.baseArrayLayer = 0;
			viewInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(Device->GetDevice(), &viewInfo, nullptr, &m_ImageViews[i]) !=
				VK_SUCCESS) {
				throw std::runtime_error("failed to create swap chain image view!");
			}
		}
	}
	void SwapChain::createRenderPass()
	{
		LOG_TRACE_VK("Create renderPass...");

		VkAttachmentDescription colorAttachment = {};//颜色附件描述
		colorAttachment.format = m_SwapChainFormat;
		colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;//描述渲染该缓冲前先清除画面（针对颜色缓冲与深度缓冲）
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;//描述渲染结束后存储画面的内容（针对颜色缓冲与深度缓冲）
		colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;//描述渲染前模板缓冲操作，这里不需要操作
		colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;//描述渲染结束后模板缓冲操作，这里不需要操作
		colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;//描述渲染前图像布局资源未定义用途
		colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;//描述渲染完成后图像资源用于呈现

		VkAttachmentReference colorAttachmentRef = {};//颜色附件索引参考
		colorAttachmentRef.attachment = 0;
		colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpassDescription = {};//子通道描述
		subpassDescription.flags = 0;
		subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;//绑定到图形管线
		subpassDescription.colorAttachmentCount = 1;
		subpassDescription.pColorAttachments = &colorAttachmentRef;

		/*子通道依赖关系，它是嵌入在 VkRenderPass 定义里的同步屏障，
		 *用来规定同一个 RenderPass 内部，子 Pass 之间（或者 RenderPass 外部和内部）的执行顺序、内存可见性、附件布局转换
		 *，替代在命令缓冲区里插 `vkCmdPipelineBarrier`*/
		VkSubpassDependency subpassDependency = {};
		subpassDependency.srcSubpass = VK_SUBPASS_EXTERNAL;//代表 RenderPass 外面的命令（RenderPass 开始前 / 结束后）
		subpassDependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;//等 srcStageMask 指定的所有阶段全部完成之后，dstStageMask 的阶段才允许开始执行受这个依赖保护的访问
		subpassDependency.srcAccessMask = 0;//标记源侧（srcSubpass 那边）做了什么类型的内存读写,填0代表什么都不做
		subpassDependency.dstSubpass = 0;
		subpassDependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		subpassDependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		/*
		* 以上结构体操作含义:
		* srcSubPass：VK_SUBPASS_EXTERNAL执行渲染操作
		* srcSubPass：等待渲染完成，获取结果，此过程发生在颜色输出阶段，不需要执行任何的资源访问操作
		* dstSubpass：不执行RenderPass外部命令
		* dstSubpass：依赖srcSubPass获取的结果，当srcSubPass完成后，把结果写入颜色附件，该过程发生在颜色输出阶段，允许附件的资源的读写
		*/

		VkRenderPassCreateInfo renderPassInfo = {};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = 1;
		renderPassInfo.pAttachments = &colorAttachment;
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpassDescription;
		renderPassInfo.dependencyCount = 1;
		renderPassInfo.pDependencies = &subpassDependency;

		if (vkCreateRenderPass(Device->GetDevice(), &renderPassInfo, nullptr, &m_renderPass) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create render pass!");
		}

	}
	void SwapChain::createFrameBuffers()
	{
		LOG_TRACE_VK("Create frame buffers...");
		m_swapChainFramebuffers.resize(m_FrameCount);
		for (int index = 0; index < m_FrameCount; index++)
		{
			std::array<VkImageView, 1> attachments = { m_ImageViews[index] };

			VkFramebufferCreateInfo framebufferInfo{};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = m_renderPass;
			framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
			framebufferInfo.pAttachments = attachments.data();
			framebufferInfo.width = m_SwapChainExtent.width;
			framebufferInfo.height = m_SwapChainExtent.height;
			framebufferInfo.layers = 1;

			if (vkCreateFramebuffer(Device->GetDevice(), &framebufferInfo, nullptr, &m_swapChainFramebuffers[index]))
				throw std::runtime_error("Failed to create frame buffers!");
		}
	}
	void SwapChain::createSynicObject()
	{
		LOG_TRACE_VK("Create synic object...");
		m_imageAvailableSemaphore.resize(m_FrameCount);
		m_renderFinishedSemaphore.resize(m_FrameCount);
		m_inFlightFence.resize(m_FrameCount);
		VkSemaphoreCreateInfo semaphorInfo{};
		semaphorInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		
		VkFenceCreateInfo fenceInfo{};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		for(uint32_t index = 0; index < m_FrameCount; index++)
			if (vkCreateSemaphore(Device->GetDevice(), &semaphorInfo, nullptr, &m_imageAvailableSemaphore[index]) != VK_SUCCESS ||
				vkCreateSemaphore(Device->GetDevice(), &semaphorInfo, nullptr, &m_renderFinishedSemaphore[index]) != VK_SUCCESS )
				throw std::runtime_error("Failed to create synic semaphor objects!");
		for (uint32_t index = 0; index < m_FrameCount; index++)
			if (vkCreateFence(Device->GetDevice(), &fenceInfo, nullptr, &m_inFlightFence[index]) != VK_SUCCESS)
				throw std::runtime_error("Failed to create synic fence objects!");
	}
	VkSurfaceFormatKHR SwapChain::chooseSurfaceFormat(const SwapChainDetails& details)
	{
		const std::vector<VkSurfaceFormatKHR>& availableFormats = details.formats;
		for (const auto& item : availableFormats)
		{
			if (item.format == VK_FORMAT_B8G8R8A8_SRGB && item.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
				return item;
		}
		LOG_WARN_VK("Surface do not support Fomat=VK_FORMAT_R8G8B8A8_SRGB; Color_space=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR ! Choose SurfaceFormat[0]");
		return availableFormats[0];
	}
	VkPresentModeKHR SwapChain::choosePresnetMode(const SwapChainDetails& details)
	{
		const std::vector<VkPresentModeKHR>& availablePresentMode = details.presentModes;
		for (const auto& item : availablePresentMode)
		{
			if (item == g_SwapChainPresentMode)
				return item;
		}
		LOG_WARN_VK("Surface do not support Present_modes = VK_PRESENT_MODE_MAILBOX_KHR ! Choose PresentMode=VK_PRESENT_MODE_FIFO_KHR");
		return VK_PRESENT_MODE_FIFO_KHR;
	}
	VkExtent2D SwapChain::chooseExtent2D(const SwapChainDetails& details)
	{
		const VkSurfaceCapabilitiesKHR& capabilities = details.capabilities;
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
			return capabilities.currentExtent;

		int width, height;
		glfwGetFramebufferSize(Device->GetWindow()->getGLFWWindow(), &width, &height);
		VkExtent2D actualExtent = {
			static_cast<uint32_t>(width),
			static_cast<uint32_t>(height)
		};
		actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
		actualExtent.height = std::clamp(actualExtent.height, capabilities.maxImageExtent.height, capabilities.maxImageExtent.height);
		return actualExtent;
	}
}