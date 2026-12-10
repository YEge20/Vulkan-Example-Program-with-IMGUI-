#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include <optional>
#include "Window.h"

namespace VKE {
#ifdef MY_VKE_DEBUG
	const bool enableVaildationLayer = true;
#else
	const bool enableVaildationLayer = false;
#endif
	//验证层名称列表
	const std::vector<const char*> VaildationLayerNames =
	{
		"VK_LAYER_KHRONOS_validation"
	};
	//设备扩展名称列表
	const std::vector<const char*> DeviceExtensionNames =
	{
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	};
	//GPU类型
	enum class GPUType
	{
		None = 0, INTEGRATED, DISCRETE,
	};
	//队列族
	struct queueFamily
	{
		std::optional<uint32_t> graphicQueueFamily;//图形队列族索引
		std::optional<uint32_t> presentQueueFamily;//呈现队列族索引
		std::optional<uint32_t> transferQueueFamily;//传输队列族索引
		bool isCompete() { return graphicQueueFamily.has_value() && presentQueueFamily.has_value() && transferQueueFamily.has_value(); }
	};
	//交换链细节
	struct SwapChainDetails
	{
		VkSurfaceCapabilitiesKHR capabilities;
		std::vector<VkSurfaceFormatKHR> formats;
		std::vector<VkPresentModeKHR> presentModes;
	};

	//图形设备
	class GraphicDevice {
	public:
		GraphicDevice(GLFW_VK_Window& window);
		~GraphicDevice();

		GraphicDevice(const GraphicDevice& device) = delete;
		void operator=(const GraphicDevice& device) = delete;

		GLFW_VK_Window* GetWindow() const { return Window; }
		VkQueue GetGraphicQueue() const { return m_graphicsQueue; }
		VkQueue GetPresentQueue() const { return m_presentQueue; }
		VkSurfaceKHR GetSurface() const { return m_surface; }
		VkInstance GetInstance() const { return m_instance; }
		VkDevice GetDevice() const { return m_logicalDevice; }
		VkPhysicalDevice GetPhyicalDevice() const { return m_device; }
		SwapChainDetails GetSwapchainDetails() { return  findSwapChainDetailsSupport(m_device, m_surface); }
		queueFamily GetQueueFamilyIndex() { return findQueueFamilyIndex(m_device); }
		VkCommandPool GetCommandPool() const { return m_commandPool; }

		//创建缓冲区，适用于各种用途的缓冲
		void CreateBuffer(
			VkDeviceSize size, 
			VkBufferUsageFlags usage, 
			VkMemoryPropertyFlags properties, 
			VkBuffer& targetBuffer, 
			VkDeviceMemory& targetMemory);
		//获取对应的缓冲区的内存分配需求，适用于为缓冲区分配显存
		VkMemoryRequirements GetBufferMemoryRequirements(VkBuffer targetBuffer);
		//复制缓冲区
		void CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
	private:
		void createInstance();
		void setupMessenger();
		void pickupPhysicalDevice();
		void createSurface();
		void createLogicalDevice();
		void CreateCommandPool();

		//Helper function

		void populateDebugUtilsMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
		bool checkVaildstionLayerSupport();
		bool checkDeviceExtensionsSupport(VkPhysicalDevice device);
		bool isDeviceSuitable(VkPhysicalDevice device, GPUType gpu_type);
		queueFamily findQueueFamilyIndex(VkPhysicalDevice device);
		SwapChainDetails findSwapChainDetailsSupport(VkPhysicalDevice device, VkSurfaceKHR surface);
		uint32_t findMemoryTypesIndex(uint32_t typeFilter, VkMemoryPropertyFlags properties);
	private:
		GLFW_VK_Window* Window;
		VkInstance m_instance = VK_NULL_HANDLE;//Vulkan实例句柄
		VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;//调试日志实例，只在Debug版本中初始化
		VkPhysicalDevice m_device = VK_NULL_HANDLE;//物理设备句柄
		VkQueue m_graphicsQueue = VK_NULL_HANDLE;//图形队列句柄
		VkQueue m_presentQueue = VK_NULL_HANDLE;//呈现队列族句柄
		VkQueue m_transferQueue = VK_NULL_HANDLE;//传输队列族句柄
		VkSurfaceKHR m_surface = VK_NULL_HANDLE;//窗口表面句柄
		VkDevice m_logicalDevice = VK_NULL_HANDLE;//逻辑设备句柄
		VkCommandPool m_commandPool = VK_NULL_HANDLE;//命令池句柄
	};
}