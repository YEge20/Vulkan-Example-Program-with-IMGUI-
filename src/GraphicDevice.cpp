#include "GraphicDevice.h"
#include "Logger.h"
#include <set>
#include "GraphicCommandBuffer.h"

namespace VKE {
	namespace Utils {
		static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
			VkDebugUtilsMessageTypeFlagsEXT messageType,
			const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* pUserData){
			switch (messageSeverity)
			{
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
				LOG_ERROR_VK("**Vaildation Layer** {0}", pCallbackData->pMessage);
				break;
			case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
				LOG_WARN_VK("**Vaildation Layer** {0}", pCallbackData->pMessage);
				break;
			}
			return VK_FALSE;
		}
		static VkResult CreateDebugUtilsMessengerEXT(
			VkInstance instance, 
			const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
			const VkAllocationCallbacks* pAllocator,
			VkDebugUtilsMessengerEXT* pDebugMessenger){
			auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
			if (func != nullptr) {
				return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
			}
			return VK_ERROR_EXTENSION_NOT_PRESENT;
		}
		static void DestroyDebugUtilsMessengerEXT(
			VkInstance instance,
			VkDebugUtilsMessengerEXT debugMessenger,
			const VkAllocationCallbacks* pAllocator){
			auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
			if (func != nullptr) {
				func(instance, debugMessenger, pAllocator);
			}
		}
	}

	GraphicDevice::GraphicDevice(GLFW_VK_Window& window)
		:Window(&window)
	{
		createInstance();
		setupMessenger();
		createSurface();
		pickupPhysicalDevice();
		createLogicalDevice();
		CreateCommandPool();
	}
	GraphicDevice::~GraphicDevice()
	{
		LOG_TRACE_VK("Destroy command pool...");
		vkDestroyCommandPool(m_logicalDevice, m_commandPool, nullptr);
		LOG_TRACE_VK("Destroy logical device...");
		vkDestroyDevice(m_logicalDevice, nullptr);
		LOG_TRACE_VK("Destroy surface...");
		vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
		if (enableVaildationLayer)
		{
			LOG_TRACE_VK("Destroy debug messenger...");
			Utils::DestroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
		}
		LOG_TRACE_VK("Destroy instance...");
		vkDestroyInstance(m_instance, nullptr);
	}
	void GraphicDevice::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& targetBuffer, VkDeviceMemory& targetMemory)
	{
		VkBufferCreateInfo bufferInfo{};
		bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bufferInfo.size = size;
		bufferInfo.usage = usage;
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		if (vkCreateBuffer(m_logicalDevice, &bufferInfo, nullptr, &targetBuffer) != VK_SUCCESS)
			throw std::runtime_error("Failed to create vertex buffer!");

		VkMemoryRequirements requirements = GetBufferMemoryRequirements(targetBuffer);
		uint32_t mempryTypeIndex = findMemoryTypesIndex(requirements.memoryTypeBits, properties);

		VkMemoryAllocateInfo allocateInfo{};
		allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocateInfo.allocationSize = requirements.size;
		allocateInfo.memoryTypeIndex = mempryTypeIndex;
		if (vkAllocateMemory(m_logicalDevice, &allocateInfo, nullptr, &targetMemory) != VK_SUCCESS)
			throw std::runtime_error("Failed to allocate vertex buffer memory!");

		vkBindBufferMemory(m_logicalDevice, targetBuffer, targetMemory, 0);
	}
	VkMemoryRequirements GraphicDevice::GetBufferMemoryRequirements(VkBuffer targetBuffer)
	{
		VkMemoryRequirements require;
		vkGetBufferMemoryRequirements(m_logicalDevice, targetBuffer, &require);
		return require;
	}
	void GraphicDevice::CopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
	{
		VkCommandBufferAllocateInfo allocateInfo{};
		allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocateInfo.commandBufferCount = 1;
		allocateInfo.commandPool = m_commandPool;
		allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		VkCommandBuffer commandBuffer_temproray = VK_NULL_HANDLE;//临时缓冲区
		if (vkAllocateCommandBuffers(m_logicalDevice, &allocateInfo, &commandBuffer_temproray) != VK_SUCCESS)
			throw std::runtime_error("Failed to allocate transfer command buffer!");
		
		GraphicCommandFunction::beginCommandBuffer(commandBuffer_temproray, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
		VkBufferCopy copyRegion{};
		copyRegion.size = size;
		copyRegion.srcOffset = 0;
		copyRegion.dstOffset = 0;
		vkCmdCopyBuffer(commandBuffer_temproray, srcBuffer, dstBuffer, 1, &copyRegion);
		GraphicCommandFunction::endCommandBuffer(commandBuffer_temproray);

		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer_temproray;

		vkQueueSubmit(m_transferQueue, 1, &submitInfo, VK_NULL_HANDLE);
		vkQueueWaitIdle(m_transferQueue);
		vkFreeCommandBuffers(m_logicalDevice, m_commandPool, 1, &commandBuffer_temproray);
	}
	uint32_t GraphicDevice::findMemoryTypesIndex(uint32_t typeFilter, VkMemoryPropertyFlags properties)
	{
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(m_device, &memProperties);

		for (uint32_t index = 0; index < memProperties.memoryTypeCount; index++)
			if ((typeFilter & (1 << index) && (memProperties.memoryTypes[index].propertyFlags & properties) == properties))
				return index;
	}
	void GraphicDevice::createInstance()
	{
		LOG_TRACE_VK("Init Vulkan instnace ...");
		if (enableVaildationLayer && !checkVaildstionLayerSupport())
		{
			throw std::runtime_error("Vulkan do not support vaildation layers!");
		}

		VkApplicationInfo appInfo = {};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = Window->m_data.name.c_str();
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_4;
		appInfo.pEngineName = "No Engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

		uint32_t glfwExtentionCount = 0;
		const char** glfwExtentions = glfwGetRequiredInstanceExtensions(&glfwExtentionCount);
		for (int i = 0; i < glfwExtentionCount; i++)
			LOG_INFO_VK("Get GLFW extension: {0}", *(glfwExtentions + i));
		std::vector<const char*> finalExtensions(glfwExtentions, glfwExtentions + glfwExtentionCount);
		if (enableVaildationLayer)
			finalExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

		VkInstanceCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;
		createInfo.enabledExtensionCount = finalExtensions.size();
		createInfo.ppEnabledExtensionNames = finalExtensions.data();
		if (enableVaildationLayer)
		{
			createInfo.enabledLayerCount = VaildationLayerNames.size();
			createInfo.ppEnabledLayerNames = VaildationLayerNames.data();
			VkDebugUtilsMessengerCreateInfoEXT messengerInfo{};
			populateDebugUtilsMessengerCreateInfo(messengerInfo);
			createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*)& messengerInfo;
		}
		else
		{
			createInfo.enabledLayerCount = 0;
			createInfo.ppEnabledLayerNames = nullptr;
			createInfo.pNext = nullptr;
		}

		VkResult result{};
		if ((result = vkCreateInstance(&createInfo, nullptr, &m_instance)) != VK_SUCCESS)
		{
			switch (result)
			{
			case VK_ERROR_INCOMPATIBLE_DRIVER:
				LOG_ERROR_VK("Driver do not support vulkan!");
				break;
			case VK_ERROR_EXTENSION_NOT_PRESENT:
				LOG_ERROR_VK("Vulkan do not support extensions witch you provided!");
				break;
			}
			throw std::runtime_error("Failed to create instance");
		}
	}
	void GraphicDevice::setupMessenger()
	{
		if (!enableVaildationLayer)
			return;
		LOG_TRACE_VK("Setup debug messenger...");
		VkDebugUtilsMessengerCreateInfoEXT createInfo{};
		populateDebugUtilsMessengerCreateInfo(createInfo);
		if (Utils::CreateDebugUtilsMessengerEXT(m_instance, &createInfo, nullptr, &m_debugMessenger) != VK_SUCCESS)
		{
			throw std::runtime_error("Faild to create debug messenger!");
		}
	}
	void GraphicDevice::createLogicalDevice()
	{
		LOG_TRACE_VK("Create logical device...");
		queueFamily queue = findQueueFamilyIndex(m_device);
		std::set<uint32_t> indices = { queue.graphicQueueFamily.value(),queue.presentQueueFamily.value() };
		std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
		float queuePriority = 1.0f;
		for (auto& index : indices)
		{
			VkDeviceQueueCreateInfo queueCreateInfo = {};
			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = index;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriority;
			queueCreateInfos.push_back(queueCreateInfo);
		}

		VkPhysicalDeviceFeatures deviceFeatures = {};//开启或关闭设备功能

		VkDeviceCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		createInfo.pQueueCreateInfos = queueCreateInfos.data();
		createInfo.pEnabledFeatures = &deviceFeatures;
		createInfo.enabledExtensionCount = static_cast<uint32_t>(DeviceExtensionNames.size());//设备扩展数量
		createInfo.ppEnabledExtensionNames = DeviceExtensionNames.data();//设备扩展名称

		if (vkCreateDevice(m_device, &createInfo, nullptr, &m_logicalDevice) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create vulkan logical device!");
		}

		vkGetDeviceQueue(m_logicalDevice, queue.graphicQueueFamily.value(), 0, &m_graphicsQueue);
		vkGetDeviceQueue(m_logicalDevice, queue.presentQueueFamily.value(), 0, &m_presentQueue);
		vkGetDeviceQueue(m_logicalDevice, queue.transferQueueFamily.value(), 0, &m_transferQueue);
	}
	void GraphicDevice::CreateCommandPool()
	{
		LOG_TRACE_VK("Create command pool...");
		queueFamily queueFamilyIndices = GetQueueFamilyIndex();
		VkCommandPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex = queueFamilyIndices.graphicQueueFamily.value();

		if (vkCreateCommandPool(m_logicalDevice, &poolInfo, nullptr, &m_commandPool) != VK_SUCCESS)
			throw std::runtime_error("Failed to create command pool!");
	}
	void GraphicDevice::createSurface()
	{
		LOG_TRACE_VK("Create window surface...");
		Window->createWindowSurface(m_instance, &m_surface);
	}
	void GraphicDevice::populateDebugUtilsMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
	{
		createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
		createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
		createInfo.pfnUserCallback = Utils::debugCallback;
		createInfo.pUserData = nullptr;  // Optional
	}
	bool GraphicDevice::checkVaildstionLayerSupport()
	{
		uint32_t layerCount;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		std::vector<VkLayerProperties> availableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

		for (const char* layerName : VaildationLayerNames) {
			bool layerFound = false;

			for (const auto& layerProperties : availableLayers) {
				if (strcmp(layerName, layerProperties.layerName) == 0) {
					layerFound = true;
					break;
				}
			}
			if (!layerFound) {
				return false;
			}
		}
		return true;
	}
	bool GraphicDevice::checkDeviceExtensionsSupport(VkPhysicalDevice device)
	{
		uint32_t extensionCount;
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
		std::vector<VkExtensionProperties> deviceExtensions(extensionCount);
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, deviceExtensions.data());
		std::set<std::string> requiredExtensions(DeviceExtensionNames.begin(), DeviceExtensionNames.end());
		for (const auto& item : deviceExtensions)
			requiredExtensions.erase(item.extensionName);
		if (requiredExtensions.empty())
			return true;
		for (const auto& item : requiredExtensions)
			LOG_ERROR_VK("device do not support extension: {0}", item.c_str());
		return false;
	}
	void GraphicDevice::pickupPhysicalDevice()
	{
		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);
		if (deviceCount == 0) {
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}
		LOG_TRACE_VK("Picking up {0} physical devices support vulkan...", deviceCount);
		std::vector<VkPhysicalDevice> devices(deviceCount);
		vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());

		for (const auto& item : devices) {
			if (isDeviceSuitable(item,GPUType::DISCRETE)) {
				m_device = item;
				break;
			}
		}
		if (m_device == VK_NULL_HANDLE)
		{
			for (const auto& item : devices) {
				if (isDeviceSuitable(item, GPUType::INTEGRATED)) {
					m_device = item;
					break;
				}
			}
		}

		if (m_device == VK_NULL_HANDLE) {
			throw std::runtime_error("failed to find a suitable GPU!");
		}
		else
		{
			VkPhysicalDeviceProperties properties{};
			vkGetPhysicalDeviceProperties(m_device, &properties);
			LOG_INFO_VK("Elect GPU Name:{0}", properties.deviceName);
		}
	}
	bool GraphicDevice::isDeviceSuitable(VkPhysicalDevice device, GPUType gpu_type)
	{
		VkPhysicalDeviceProperties properties{};
		VkPhysicalDeviceFeatures features{};
		vkGetPhysicalDeviceProperties(device, &properties);
		vkGetPhysicalDeviceFeatures(device, &features);

		VkPhysicalDeviceType targetGPUType{};
		switch (gpu_type)
		{
		case GPUType::None:
			targetGPUType = VK_PHYSICAL_DEVICE_TYPE_CPU;
			break;
		case GPUType::INTEGRATED:
			targetGPUType = VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
			break;		
		case GPUType::DISCRETE:
			targetGPUType = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
			break;
		}
		queueFamily queueFamily = findQueueFamilyIndex(device);
		bool extensionAduqate = checkDeviceExtensionsSupport(device);
		bool SwapChainAdquate = false;
		if (extensionAduqate)
		{
			std::set<const char*> ExtensionName(DeviceExtensionNames.begin(), DeviceExtensionNames.end());
			if (ExtensionName.find(VK_KHR_SWAPCHAIN_EXTENSION_NAME) != ExtensionName.end())
			{
				SwapChainDetails details{};
				details = findSwapChainDetailsSupport(device, m_surface);
				SwapChainAdquate = !details.formats.empty() && !details.presentModes.empty();
			}
		}
		return (properties.deviceType == targetGPUType) &&
				features.geometryShader &&
				queueFamily.isCompete() &&
				extensionAduqate &&
				SwapChainAdquate;
	}
	queueFamily GraphicDevice::findQueueFamilyIndex(VkPhysicalDevice device)
	{
		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());
		int index = 0;
		queueFamily foundQueueFamily{};
		for (const auto& item : queueFamilies)
		{
			if (item.queueFlags & VK_QUEUE_TRANSFER_BIT)
				foundQueueFamily.transferQueueFamily = index;

			if (item.queueFlags & VK_QUEUE_GRAPHICS_BIT)
				foundQueueFamily.graphicQueueFamily = index;
			VkBool32 presentSupport = false;

			vkGetPhysicalDeviceSurfaceSupportKHR(device, index, m_surface, &presentSupport);
			if (presentSupport == VK_TRUE)
				foundQueueFamily.presentQueueFamily = index;

			if (foundQueueFamily.isCompete())
				break;
			index++;
		}
		return foundQueueFamily;
	}
	SwapChainDetails GraphicDevice::findSwapChainDetailsSupport(VkPhysicalDevice device, VkSurfaceKHR surface)
	{
		SwapChainDetails details;
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

		uint32_t formatCount;
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

		if (formatCount != 0) {
			details.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
		}

		uint32_t presentModeCount;
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

		if (presentModeCount != 0) {
			details.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(
				device,
				surface,
				&presentModeCount,
				details.presentModes.data());
		}
		return details;
	}
}