#include "GraphicDevice.h"
#include "Logger.h"

namespace VKE {
	GraphicDevice::GraphicDevice(GLFW_VK_Window& window)
		:Window(window)
	{
		createInstance();
	}
	GraphicDevice::~GraphicDevice()
	{
	}
	void GraphicDevice::createInstance()
	{
		LOG_TRACE_vk("Init Vulkan instnace and device...");

		VkApplicationInfo appInfo = {};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = Window.m_window_name.c_str();
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_4;
		appInfo.pEngineName = "No Engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

		uint32_t glfwExtentionCount = 0;
		const char** glfwExtentions = glfwGetRequiredInstanceExtensions(&glfwExtentionCount);
		for (int i = 0; i < glfwExtentionCount; i++)
			LOG_INFO_vk("Get GLFW extension: {0}", *(glfwExtentions + i));

		VkInstanceCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;
		createInfo.enabledExtensionCount = glfwExtentionCount;
		createInfo.ppEnabledExtensionNames = glfwExtentions;
	}
}