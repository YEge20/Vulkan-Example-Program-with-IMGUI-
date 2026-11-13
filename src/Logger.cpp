#include "Logger.h"

std::shared_ptr<spdlog::logger> Logger::s_VulkanLogger;
std::shared_ptr<spdlog::logger> Logger::s_AudioLogger;
std::shared_ptr<spdlog::logger> Logger::s_ClientLogger;

void Logger::Init()
{
	spdlog::set_pattern("%^[%T] <%n> %v%$");
	s_VulkanLogger = spdlog::stdout_color_mt("Vulkan");
	s_VulkanLogger->set_level(spdlog::level::trace);

	s_ClientLogger = spdlog::stdout_color_mt("Client");
	s_ClientLogger->set_level(spdlog::level::trace);

	s_AudioLogger = spdlog::stdout_color_mt("OpenAL");
	s_AudioLogger->set_level(spdlog::level::trace);
}