#pragma once
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <string>
namespace VKE {
	class GLFW_VK_Window
	{
	public:
		//初始化窗口
		GLFW_VK_Window() = default;
		GLFW_VK_Window(uint32_t width, uint32_t height, const std::string& name);
		~GLFW_VK_Window();
		GLFW_VK_Window(const GLFW_VK_Window&) = delete;
		GLFW_VK_Window& operator =(const GLFW_VK_Window&) = delete;
		//创建窗口表面层
		void createWindowSurface(VkInstance instance, VkSurfaceKHR* surface);
		//检查是否关闭窗口
		bool shouldClose();
		//执行窗口的回调事件
		void pollEvent();
		//返回glfwwindow句柄
		GLFWwindow* getGLFWWindow() const { return m_window; }
		//返回窗口的大小
		VkExtent2D GetExtent() { return { m_width, m_height }; }
	public:
		uint32_t m_width = 0, m_height = 0;
		std::string m_window_name;
	private:
		void init();
		GLFWwindow* m_window = nullptr;
	};
}

