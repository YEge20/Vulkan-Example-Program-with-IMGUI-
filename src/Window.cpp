#include "Window.h"
#include <stdexcept>
#include "Logger.h"
namespace VKE
{
	GLFW_VK_Window::GLFW_VK_Window(uint32_t width, uint32_t height, const std::string& name)
	{
		m_data.width = width;
		m_data.height = height;
		m_data.name = name;
		LOG_TRACE("Creating GLFW Window...");
		init();
	}

	GLFW_VK_Window::~GLFW_VK_Window()
	{
		LOG_TRACE("Destroy GLFW Window...");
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

	void GLFW_VK_Window::resetWindowResizeEvent()
	{
		m_data.is_changedWindowSize = false;
	}

	void GLFW_VK_Window::init()
	{
		glfwInit();
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
		m_window = glfwCreateWindow(m_data.width, m_data.height, m_data.name.c_str(), nullptr, nullptr);
		glfwSetWindowUserPointer(m_window, &m_data);
		glfwSetWindowSizeCallback(m_window, [](GLFWwindow* window, int width, int height)
			{
				LOG_INFO("Resize Window! size: ({0} x {1})", width, height);
				WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
				int fb_width_, fb_height_, width_, height_;
				glfwGetFramebufferSize(window, &fb_width_, &fb_height_);
				glfwGetWindowSize(window, &width_, &height_);
				data.width = width_, data.height = height_;
				data.fb_width = width_, data.fb_height = height_;
				data.is_changedWindowSize = true;
				glfwWaitEvents();
			});
	}
}
