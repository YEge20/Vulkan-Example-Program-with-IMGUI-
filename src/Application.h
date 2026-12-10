#pragma once
#include "Window.h"
#include "Audio.h"
#include "GraphicDevice.h"
#include "GraphicCommandBuffer.h"
#include "SwapChain.h"
#include "PipeLine.h"
#include "TimeStep.h"
#include <memory>
#include <vector>

class Application
{
public:
	Application();
	~Application();
	Application(const Application&) = delete;
	Application& operator =(const Application&) = delete;

	void run();
public:
	const uint32_t width = 1000;
	const uint32_t height = 800;
	const std::string name = "VK_Program";
private:
	void drawFrame();
	void ResizeSwapchain();

	void CreateImguiDescriptorPool();
private:
	OAL::Device m_sound_device;
	VKE::GLFW_VK_Window m_window{ width, height, name };
	VKE::GraphicDevice m_gpu_device{ m_window };
	VKE::SwapChain m_swapchain{ m_gpu_device };
	VKE::GraphicDrawCommandBuffer m_commandBuffer{ m_gpu_device, m_swapchain };
	const std::vector<VKE::VertexInput> m_VerteciesData = {
		{ glm::vec3(-0.5f,-0.5f,0.0f), glm::vec4(1.0f,0.0f,0.0f,1.0f)},
		{ glm::vec3( 0.5f,-0.5f,0.0f), glm::vec4(0.0f,1.0f,0.0f,1.0f)},
		{ glm::vec3( 0.5f, 0.5f,0.0f), glm::vec4(1.0f,1.0f,0.0f,1.0f)},
		{ glm::vec3(-0.5f, 0.5f,0.0f), glm::vec4(0.0f,0.0f,1.0f,1.0f)}
	};
	VKE::VertexBuffer m_VertexBuffer{ m_gpu_device, m_VerteciesData };
	const std::vector<uint32_t> m_IndeciesData = {
		0,1,2,   2,3,0
	};
	VKE::IndexBuffer m_IndexBuffer{ m_gpu_device, m_IndeciesData };
	VKE::PipeLine m_pipeline{ m_gpu_device, m_swapchain };

	VkDescriptorPool m_ImguiVkDescriptorPool = VK_NULL_HANDLE;
	uint32_t m_currentIndex = 0;//交换链同步索引
	uint32_t m_imageIndex = 0;//交换链图片同步索引
	double m_LastTime = 0.0f;
	EVE::TimeStep m_timeStep;
	bool m_show_demo = true;
};
