#pragma once
#include "Window.h"
#include "Audio.h"
#include "GraphicDevice.h"
#include "GraphicPipeline.h"
#include "GraphicSwapchain.h"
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
	const uint32_t width = 800;
	const uint32_t height = 600;
	const std::string name = "VK_Program";

private:
	void createPipelineLayout();
	void createPipeline();
	void createCommandBuffers();
	void drawFrame();

private:
	OAL::Device m_sound_device;
	VKE::GLFW_VK_Window m_window{ width, height, name };
	VKE::GraphicDevice m_gpu_device{ m_window };
	VKE::DeviceSwapChain m_Swapchain{ m_gpu_device, m_window.GetExtent() };
	std::unique_ptr<VKE::GraphicPipeline> m_gpu_pipeline;
	VkPipelineLayout m_pipeline_layout;
	std::vector<VkCommandBuffer> m_commandBuffers;
	//{
	//	m_gpu_device,
	//	"./src_glsl/simple_shader.vert.spv",
	//	"./src_glsl/simple_shader.frag.spv",
	//	VKE::GraphicPipeline::defaultPipelineConfigInfo(width, height)
	//};
	double m_LastTime = 0.0f;
	EVE::TimeStep m_timeStep;
};
