#pragma once
namespace EVE {
	class TimeStep
	{
	public:
		TimeStep(float time = 0.0f) 
			:m_time(time)
		{}

		operator float() { return m_time; }
		static double GetTime();
		float GetSeconds() const { return m_time; }
		float GetMilleSeconds() const { return 1000.0f * m_time; }
	private:
		float m_time;
	};
}