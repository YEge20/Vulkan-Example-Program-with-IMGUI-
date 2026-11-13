#include "TimeStep.h"
#include <GLFW/glfw3.h>

namespace EVE {
	double TimeStep::GetTime()
	{
		double Time = glfwGetTime();
		return Time;
	}
}