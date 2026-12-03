#pragma once
#include "GraphicDevice.h"
#include "Window.h"

namespace VKE {
	const VkPresentModeKHR g_SwapChainPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
	//交换链
	class SwapChain
	{
	public:
		SwapChain(GraphicDevice& device);
		~SwapChain();

		SwapChain(const SwapChain& other) = delete;
		void operator=(const SwapChain& other) = delete;

		VkSwapchainKHR getSwapChain()const { return m_SwapChain; }
		VkExtent2D getExtent() const { return m_SwapChainExtent; }
		VkRenderPass getRenderPass() const { return m_renderPass; }
		std::vector<VkFramebuffer> getFrameBuffers() const { return m_swapChainFramebuffers; }
		uint32_t getFrameBufferCount() { return m_FrameCount; }
		uint32_t getMinImageCount();
		VkSemaphore getImageAvailableSemaphore(uint32_t currentIndex) { return m_imageAvailableSemaphore.at(currentIndex); }
		VkSemaphore getRenderFinishedSemaphore(uint32_t currentIndex) { return m_renderFinishedSemaphore.at(currentIndex); }
		VkFence getFlightFence(uint32_t currentIndex) { return m_inFlightFence.at(currentIndex); }

		void recreateSwapchain(uint32_t width, uint32_t height);
	private:
		void createSwapChain();
		void CreateImageViews();
		void createRenderPass();
		void createFrameBuffers();
		void createSynicObject();
		//helper function

		void GetSwapChainImages(std::vector<VkImage>& images);
		VkSurfaceFormatKHR chooseSurfaceFormat(const SwapChainDetails& details);
		VkPresentModeKHR choosePresnetMode(const SwapChainDetails& details);
		VkExtent2D chooseExtent2D(const SwapChainDetails& details);
	private:
		GraphicDevice* Device;
		VkSwapchainKHR m_SwapChain = VK_NULL_HANDLE;//交换链句柄
		VkFormat m_SwapChainFormat;//交换链画面的格式
		VkExtent2D m_SwapChainExtent;//交换链的画面大小
		std::vector<VkImage> m_SwapChainImages;//交换链的图像数据句柄，用于存储数据
		std::vector<VkImageView> m_ImageViews;//交换链的图像试图句柄，用于解析图像数据
		VkRenderPass m_renderPass = VK_NULL_HANDLE;//渲染通道句柄，描述渲染附件的布局以及使用方式
		std::vector<VkFramebuffer> m_swapChainFramebuffers;//交换链的帧缓冲句柄容器

		uint32_t m_FrameCount = 0;
		std::vector<VkSemaphore> m_imageAvailableSemaphore;//可用图像信号量句柄
		std::vector<VkSemaphore> m_renderFinishedSemaphore;//渲染完成信号量句柄
		std::vector<VkFence> m_inFlightFence;//栅栏句柄
	};
}