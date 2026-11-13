#pragma once
#include "Window.h"
#include <vector>

namespace VKE{
	//交换链支持细节
	struct SwapChainSupportDetails {
		VkSurfaceCapabilitiesKHR capabilities;
		std::vector<VkSurfaceFormatKHR> formats;
		std::vector<VkPresentModeKHR> presentModes;
	};
	//队列族索引
	struct QueueFamilyIndices {
		uint32_t graphicsFamily;
		uint32_t presentFamily;
		bool graphicsFamilyHasValue = false;
		bool presentFamilyHasValue = false;
		bool isComplete() { return graphicsFamilyHasValue && presentFamilyHasValue; }
	};
	//渲染设备
	class GraphicDevice
	{
	public:
#ifdef MY_VKE_RELEASE
		const bool enableValidationLayers = false;
#else
		const bool enableValidationLayers = true;
#endif
	public:
		GraphicDevice(GLFW_VK_Window& window);
		~GraphicDevice();
		GraphicDevice(const GraphicDevice&) = delete;
		GraphicDevice operator=(const GraphicDevice&) = delete;

		VkDevice getVkDevice() const { return device_; }
		VkSurfaceKHR getVkSurface() const { return surface_; }
		QueueFamilyIndices findPhysicalQueueFamilies() { return findQueueFamilies(physicalDevice); }
		SwapChainSupportDetails getSwapChainSupport() { return querySwapChainSupport(physicalDevice); }
		VkQueue getVkGraphicQueue() const { return graphicsQueue_; }
		VkQueue getVkPresentQueue() const { return presentQueue_; }
		VkCommandPool getVkCommandPool() const { return commandPool_; }

		VkFormat findSupportedFormat(
			const std::vector<VkFormat>& candidates, 
			VkImageTiling tiling, 
			VkFormatFeatureFlags features);
		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
		void createImageWithInfo(
			const VkImageCreateInfo& imageInfo,
			VkMemoryPropertyFlags properties,
			VkImage& image,
			VkDeviceMemory& imageMemory);
	private:
		const std::vector<const char*> validationLayers = { "VK_LAYER_KHRONOS_validation" };
		const std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

		GLFW_VK_Window& m_window;
		VkInstance instance;
		VkDebugUtilsMessengerEXT debugMessenger;

		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkDevice device_;
		VkSurfaceKHR surface_;
		VkQueue graphicsQueue_;
		VkQueue presentQueue_;
		VkCommandPool commandPool_;

	private:
		//创建vkInstance
		void createInstance();
		//正式创建验证层
		void setupDebugMessenger();
		//让窗口创建表面层
		void createSurface();
		//选择物理设备
		void pickPhysicalDevice();
		//创建逻辑设备
		void createLogicalDevice();
		//创建命令池
		void createCommandPool();

		// helper functions//
		
		bool isDeviceSuitable(VkPhysicalDevice device);
		std::vector<const char*> getRequiredExtensions();
		bool checkValidationLayerSupport();
		QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
		void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		void hasGlfwRequiredInstanceExtensions();
		bool checkDeviceExtensionSupport(VkPhysicalDevice device);
		SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
	};
}
