#include "Application.h"
#include <stdexcept>
#include <array>

Application::Application()
{
}
Application::~Application()
{
}
void Application::run()
{
	while (!m_window.shouldClose())
	{
		double time = EVE::TimeStep::GetTime();
		m_timeStep = (float)(time - m_LastTime);
		m_LastTime = time;
		m_window.pollEvent();
	}
}

