#pragma once
#include "Window.h"
#include "Audio.h"
#include "GraphicDevice.h"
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
	OAL::Device m_sound_device;
	VKE::GLFW_VK_Window m_window{ width, height, name };
	VKE::GraphicDevice m_gpu_device{ m_window };
	double m_LastTime = 0.0f;
	EVE::TimeStep m_timeStep;
};
