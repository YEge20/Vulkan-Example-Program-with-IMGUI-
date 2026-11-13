#pragma once
#include <memory>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/fmt/ostr.h>
class Logger
{
public:
	//初始化日志报告器，在main()中执行
	static void Init();

	static std::shared_ptr<spdlog::logger>& GetCoreLogger() { return s_VulkanLogger; }
	static std::shared_ptr<spdlog::logger>& GetAudioLogger() { return s_AudioLogger; }
	static std::shared_ptr<spdlog::logger>& GetClientLogger() { return s_ClientLogger; }

private:
	static std::shared_ptr<spdlog::logger> s_VulkanLogger;
	static std::shared_ptr<spdlog::logger> s_ClientLogger;
	static std::shared_ptr<spdlog::logger> s_AudioLogger;
};

/*以下是Vulkan日志报告所使用的宏*/

#define LOG_ERROR_vk(...) ::Logger::GetCoreLogger()->error(__VA_ARGS__)
#define LOG_WARN_vk(...) ::Logger::GetCoreLogger()->warn(__VA_ARGS__)
#define LOG_TRACE_vk(...) ::Logger::GetCoreLogger()->trace(__VA_ARGS__)
#define LOG_INFO_vk(...) ::Logger::GetCoreLogger()->info(__VA_ARGS__)

/* 这是OpenAL日志报告所使用的宏 */

#define LOG_ERROR_AL(...) ::Logger::GetAudioLogger()->error(__VA_ARGS__)
#define LOG_WARN_AL(...) ::Logger::GetAudioLogger()->warn(__VA_ARGS__)
#define LOG_TRACE_AL(...) ::Logger::GetAudioLogger()->trace(__VA_ARGS__)
#define LOG_INFO_AL(...) ::Logger::GetAudioLogger()->info(__VA_ARGS__)

/*以下是客户端报告所使用的宏*/

#define LOG_ERROR(...) ::Logger::GetClientLogger()->error(__VA_ARGS__)
#define LOG_WARN(...) ::Logger::GetClientLogger()->warn(__VA_ARGS__)
#define LOG_TRACE(...) ::Logger::GetClientLogger()->trace(__VA_ARGS__)
#define LOG_INFO(...) ::Logger::GetClientLogger()->info(__VA_ARGS__)