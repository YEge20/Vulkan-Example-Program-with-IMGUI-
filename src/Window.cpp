#include "Window.h"
#include <stdexcept>
#include "Logger.h"
namespace VKE
{
	GLFW_VK_Window::GLFW_VK_Window(uint32_t width, uint32_t height, const std::string& name)
		:m_width(width), m_height(height), m_window_name(name)
	{
		LOG_TRACE("Creating GLFW Window...");
		init();
	}

	GLFW_VK_Window::~GLFW_VK_Window()
	{
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}

	void GLFW_VK_Window::createWindowSurface(VkInstance instance, VkSurfaceKHR* surface)
	{
		if (glfwCreateWindowSurface(instance, m_window, nullptr, surface)!= VK_SUCCESS)
			throw std::runtime_error("failed to create window surface!");
	}

	bool GLFW_VK_Window::shouldClose()
	{
		return glfwWindowShouldClose(m_window);
	}

	void GLFW_VK_Window::pollEvent()
	{
		glfwPollEvents();
	}

	void GLFW_VK_Window::init()
	{
		glfwInit();
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
		m_window = glfwCreateWindow(m_width, m_height, m_window_name.c_str(), nullptr, nullptr);
	}
}
