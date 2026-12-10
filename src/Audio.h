#pragma once
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/efx.h>

#include <string>
#include <glm.hpp>
namespace OAL
{
	// 当前OpenAL设置分配性能
	// 音频循环缓冲参数：period = 4, period_size = 512
	// 计算音频通道数：2(立体声模式)
	// 播放资源参数极限：source = 256, effect_slot = 64, send = 2

	//音频设备
	class Device
	{
	public:
		Device();
		~Device();
		void SetListener_pos(const glm::vec3& position);
		void SetListener_rota(float yaw, float pitch);
	private:
		ALCcontext* m_context = nullptr;
		ALCdevice* m_device = nullptr;
		glm::vec3 m_listener_pos = { 0,0,0 };
		float m_yaw = 0.0f;
		float m_pitch = 0.0f;
	};
	//音频缓冲，如果音频是单通道则自动使用3D音效，多通道不会使用
	class Buffer
	{
	public:
		Buffer(const std::string& filePath);
		~Buffer();
		ALuint& GetID() { return m_buffer; }
		ALenum& GetFormate() { return m_fmt; }
	private:
		ALuint m_buffer = 0;
		ALenum m_fmt = 0;
		std::string m_filePath;
	};

	//滤波器类型
	enum class FilterType
	{
		LOW_PASS = 0,HIGH_PASS
	};
	//滤波器参数表
	struct FilterList
	{
		FilterType type = FilterType::LOW_PASS;
		float gain = 1.0f;
		float low_freq_gain = 1.0f;//类型设置为高通时需要设置低通增益
		float high_freq_gain = 1.0f;//类型设置为低通时需要设置高通增益
	};
	//滤波器,用于预处理输入进效果器的音频样本信息
	class Filter
	{
	public:
		Filter();
		~Filter();
		void Setting(const FilterList& list);
		ALuint GetID() const { return m_filter; }

	private:
		ALuint m_filter = 0;
		FilterList m_list;
	};

	//混响器列表
	struct ReverbList
	{
		float density = 1.0f;//后期混响模态密度，影响混响色彩，越高越顺滑；取值范围：0~1，默认1.0
		float diffusion = 1.0f;//混响扩散度，越低越像离散回声，越高越平滑混响；取值范围：0~1，默认1.0

		float gain = 0.38f;//总混响增益（早期反射 + 后期混响）；取值范围：0~1，默认0.38
		float gain_hf = 0.89f;//混响高频全局衰减（反射信号的低通）；取值范围0~1，默认0.89

		float decay_time = 1.49f;//混响衰减时间；取值范围：0.1~20.0秒，默认1.49
		float decay_hfration = 0.83f;//高频衰减倍率：HF 衰减 = DecayTime × DecayHFRatio；取值范围：0.1~2，默认0.83

		float reflections_gain = 0.05f;//早期反射（前次反射声）增益；取值范围：0~3.16，默认0.05
		float reflections_delay = 0.007f; //早期反射延迟：直达声到第一次反射声的时间；取值范围：0~0.3秒，默认0.007

		float late_reverb_gain = 1.26f;//后期混响增益（衰减拖尾部分）；取值范围：0~10，默认1.26
		float late_reverb_delay = 0.011f;//后期混响起始：相对于第一次早期反射的延迟；取值范围：0~0.1秒，默认0.011

		float air_absorption_gainhf = 0.994f; //空气高频吸收，随距离衰减高频；取值范围：0.892~1，默认0.994
		float room_rolloff_factor = 0.0f;//声源距离对混响的衰减系数；取值范围：0~10，默认0

		bool decay_hflimit = true;//限制 HF 衰减，防止极端 HFRatio 导致无上限衰减；默认true
	};
	//回声效果列表
	struct EchoList
	{
		float delay = 0.1f; //第一个回声抽头的基础延迟，原声发出之后，等待这个时间，输出第一路延迟信号（0.0 ~ 0.207，默认 0.10）
		float LR_delay = 0.1f;//第二个抽头相对于第一个抽头的额外延时（0.0 ~ 0.404，默认 0.10）
		float damping = 0.5f;//反馈回路的高频衰减。（0.0 ~ 0.99，默认 0.5）
		float feedback = 0.5f;//有多少回声信号重新送回延迟线输入端，用来继续生成下一轮回声（0.0 ~ 1.0，默认 0.5）
		float spread = 0.0f;//控制两个延迟抽头的立体声分布（-1.0 ~ +1.0，默认 0.0）
	};
	//音频合成器与插槽
	class Effect
	{
	public:
		Effect();
		~Effect();
		void SetGain(float gain);
		void Setting(const ReverbList& list);
		void Setting(const EchoList& list);
		ALuint GetEffectID() const { return m_effect; }
		ALuint GetSlotID() const { return m_slot; }
	private:
		ALuint m_effect = 0;
		ALuint m_slot = 0;
		float m_gain = 1.0f;
		ReverbList m_list;
		EchoList m_list_1;
	};

	//播放源设置
	struct SourceSetting
	{
		bool is_repeate = false;	//是否重复播放
		float volumn = 1.0f;		//音源的大小，控制最终输出的音频的大小
	};
	//播放源的3D效果设置
	struct Source3DSetting
	{
		float rollOffFactor = 0.0f;		//设置音源的衰减,设置为0则不衰减，默认0
		float minDistance = 2.0f;		//设置最小距离，小于这个距离，音量不会再变大，默认2
		float maxDistance = 20.0f;		//设置最大距离，大于这个距离，音量不会再变小，默认20
		glm::vec3 Position = { 0,0,0 };	//设置音源播放位置，默认{0,0,0}
		glm::vec3 Velocity = { 0,0,0 };	//设置当前音源的速度(可用于多普勒效应)，默认{0,0,0}
	};
	//播放源的状态
	enum class SourceStatus
	{
		Unknow = 0,
		Inital,
		Playing,
		Paused,
		Stop
	};
	//播放源
	class Source 
	{
	public:
		Source();
		~Source();
		//设置整体播放设置
		void GeneralSetting(SourceSetting setting);
		//设置播放源的物理信息
		void PhysicSetting(Source3DSetting setting);
		//设置播放内容
		void SetBuffer(Buffer* buffer);
		//设置合成器(测试阶段目前只挂载1个)
		void SetEffect(Effect* effect, Filter* filter = nullptr);
		//设置直通滤波器
		void SetDirectFilter(Filter* filter);

		void RemoveBuffer();
		void RemoveEffect();
		void RemoveDirectFilter();

		void Start();
		void Pause();
		void Resume();
		void Stop();

		void UpdataStatus();
		SourceStatus GetStatus() const;
	private:
		ALuint m_source = 0;
		SourceStatus m_Status = SourceStatus::Unknow;
		Buffer* m_Buffer = nullptr;
		Filter* m_filter = nullptr;
		Filter* m_filter_direct = nullptr;
		Effect* m_effect = nullptr;
		SourceSetting m_setting;
		Source3DSetting m_3dSetting;
	};
}