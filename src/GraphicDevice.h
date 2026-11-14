#include <vulkan/vulkan.h>
#include "Window.h"

namespace VKE {
	class GraphicDevice {
	public:
		GraphicDevice(GLFW_VK_Window& window);
		~GraphicDevice();

	private:
		void createInstance();
	private:
		GLFW_VK_Window& Window;
		VkInstance instance = VK_NULL_HANDLE;
	};
}