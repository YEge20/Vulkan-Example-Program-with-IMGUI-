#include "Audio.h"
#include "audio_decoder.h"
#include "Logger.h"
#include <gtc/quaternion.hpp>

namespace OAL {
#define CHECK_AL_ERROR {\
	ALenum error_code = alGetError();\
	if(error_code != AL_NO_ERROR) LOG_ERROR_AL("AL Error code: {0}", error_code);}\

	static LPALGENEFFECTS alGenEffects = nullptr;
	static LPALDELETEEFFECTS alDeleteEffects = nullptr;
	static LPALEFFECTI alEffecti = nullptr;
	static LPALEFFECTF alEffectf = nullptr;

	static LPALGENFILTERS alGenFilters = nullptr;
	static LPALDELETEFILTERS alDeleteFilters = nullptr;
	static LPALFILTERI alFilteri = nullptr;
	static LPALFILTERF alFilterf = nullptr;

	static LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = nullptr;
	static LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = nullptr;
	static LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = nullptr;
	static LPALAUXILIARYEFFECTSLOTF alAuxiliaryEffectSlotf = nullptr;

	///////////////////////Device///////////////////////

	Device::Device()
	{
		m_device = alcOpenDevice(nullptr);
		if (m_device)
		{
			LOG_TRACE_AL("Init OpenAL context and device...");
			m_context = alcCreateContext(m_device, nullptr);
			alcMakeContextCurrent(m_context);
			alListener3f(AL_POSITION, m_listener_pos.x, m_listener_pos.y, m_listener_pos.z);//设置收听的位置，全局唯一
			alListenerf(AL_GAIN, 1.0f);//整体的音量大小系数

			if (alcIsExtensionPresent(m_device, "ALC_EXT_EFX") == AL_FALSE)
			{
				LOG_WARN_AL("EFX扩展不存在，混响完全无法工作\n");
				return;
			}

			alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
			alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
			alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
			alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");

			alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
			alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alDeleteFilters");
			alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
			alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");

			alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
			alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
			alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
			alAuxiliaryEffectSlotf = (LPALAUXILIARYEFFECTSLOTF)alGetProcAddress("alAuxiliaryEffectSlotf");

			if (!alGenEffects || !alGenFilters || !alGenAuxiliaryEffectSlots)
				LOG_ERROR_AL("This Device is not support OpenAL EFX!");

			const ALCchar* al_vers = alGetString(AL_VERSION);
			LOG_INFO_AL("OpenAL version:{0}", al_vers);
		}
	}
	Device::~Device()
	{
		LOG_TRACE_AL("Destroy OpenAL contex and device...");
		if (m_context)
			alcDestroyContext(m_context);
		if (m_device)
			alcCloseDevice(m_device);
	}
	void Device::SetListener_pos(const glm::vec3& position)
	{
		m_listener_pos = position;
		alListener3f(AL_POSITION, m_listener_pos.x, m_listener_pos.y, m_listener_pos.z);//设置收听的位置，全局唯一
	}

	void Device::SetListener_rota(float yaw, float pitch)
	{
		m_yaw = glm::radians(yaw), m_pitch = glm::radians(pitch);
		glm::quat quat = glm::quat(glm::vec3(-m_pitch, -m_yaw, 0));
		glm::vec3 openal_forward = glm::mat4_cast(quat) * glm::vec4(0, 0, -1, 1);
		float setting[6] = { openal_forward.x,openal_forward.y,openal_forward.z,0,1,0 };
		alListenerfv(AL_ORIENTATION, setting);// 设置收听者的方向旋转
	}

	///////////////////////Buffer///////////////////////

	Buffer::Buffer(const std::string& filePath)
		:m_filePath{filePath}
	{
		LOG_TRACE_AL("Creating Buffer by file: {0}",filePath.c_str());
		alGenBuffers(1, &m_buffer);
		AudioPCMData Data;
		if (!LoadAudioData(m_filePath, Data))
		{
			alDeleteBuffers(1, &m_buffer);
			return;
		}
		if (Data.channels == 1)
			m_fmt = AL_FORMAT_MONO16;
		else
			m_fmt = AL_FORMAT_STEREO16;
		alBufferData(m_buffer, 
			m_fmt,
			Data.PCMData_16,
			(ALsizei)(Data.frameCount * Data.channels * sizeof(int16_t)),
			(ALsizei)Data.sampleRate);
		FreeAudioData(Data);
	}
	Buffer::~Buffer()
	{
		LOG_TRACE_AL("Destroy Buffer: {0}...", m_filePath);
		alDeleteBuffers(1, &m_buffer);
	}

	///////////////////Effect////////////////////////

	Effect::Effect()
	{
		alGenEffects(1, &m_effect);CHECK_AL_ERROR

		alGenAuxiliaryEffectSlots(1, &m_slot); CHECK_AL_ERROR
		alAuxiliaryEffectSloti(m_slot, AL_EFFECTSLOT_EFFECT, m_effect); CHECK_AL_ERROR
		alAuxiliaryEffectSlotf(m_slot, AL_EFFECTSLOT_GAIN, m_gain); CHECK_AL_ERROR
	}

	Effect::~Effect()
	{
		alDeleteEffects(1, &m_effect); CHECK_AL_ERROR
		alDeleteAuxiliaryEffectSlots(1, &m_slot); CHECK_AL_ERROR
	}

	void Effect::SetGain(float gain)
	{
		m_gain = gain;
		alAuxiliaryEffectSlotf(m_slot, AL_EFFECTSLOT_GAIN, m_gain);CHECK_AL_ERROR
	}

	void Effect::Setting(const ReverbList& list)
	{
		m_list = list;

		alEffecti(m_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB); CHECK_AL_ERROR

		alEffectf(m_effect, AL_REVERB_DENSITY, m_list.density); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_DIFFUSION, m_list.diffusion); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_GAIN, m_list.gain); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_GAINHF, m_list.gain_hf); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_DECAY_TIME, m_list.decay_time); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_DECAY_HFRATIO, m_list.decay_hfration); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_REFLECTIONS_GAIN, m_list.reflections_gain); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_REFLECTIONS_DELAY, m_list.reflections_delay); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_LATE_REVERB_GAIN, m_list.late_reverb_gain); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_LATE_REVERB_DELAY, m_list.late_reverb_delay); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, m_list.air_absorption_gainhf); CHECK_AL_ERROR
		alEffectf(m_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, m_list.room_rolloff_factor); CHECK_AL_ERROR
		alEffecti(m_effect, AL_REVERB_DECAY_HFLIMIT, m_list.decay_hflimit ? AL_TRUE :AL_FALSE); CHECK_AL_ERROR

		alAuxiliaryEffectSloti(m_slot, AL_EFFECTSLOT_EFFECT, m_effect); CHECK_AL_ERROR//重新绑定更新slot参数
	}

	void Effect::Setting(const EchoList& list)
	{
		m_list_1 = list;

		alEffecti(m_effect, AL_EFFECT_TYPE, AL_EFFECT_ECHO); CHECK_AL_ERROR
		alEffectf(m_effect, AL_ECHO_DELAY, m_list_1.delay); CHECK_AL_ERROR
		alEffectf(m_effect, AL_ECHO_LRDELAY, m_list_1.LR_delay); CHECK_AL_ERROR
		alEffectf(m_effect, AL_ECHO_DAMPING, m_list_1.damping); CHECK_AL_ERROR
		alEffectf(m_effect, AL_ECHO_FEEDBACK, m_list_1.feedback); CHECK_AL_ERROR
		alEffectf(m_effect, AL_ECHO_SPREAD, m_list_1.spread); CHECK_AL_ERROR

		alAuxiliaryEffectSloti(m_slot, AL_EFFECTSLOT_EFFECT, m_effect); CHECK_AL_ERROR//重新绑定更新slot参数
	}

	///////////////////Filter//////////////////////////////

	Filter::Filter()
	{
		alGenFilters(1, &m_filter); CHECK_AL_ERROR
	}

	Filter::~Filter()
	{
		alDeleteFilters(1, &m_filter); CHECK_AL_ERROR
	}

	void Filter::Setting(const FilterList& list)
	{
		m_list = list;
		if (m_list.type == FilterType::LOW_PASS)
		{
			alFilteri(m_filter, AL_FILTER_TYPE, AL_FILTER_LOWPASS); CHECK_AL_ERROR
			alFilterf(m_filter, AL_LOWPASS_GAIN, m_list.gain); CHECK_AL_ERROR
			alFilterf(m_filter, AL_LOWPASS_GAINHF, m_list.high_freq_gain); CHECK_AL_ERROR
		}
		else if (m_list.type == FilterType::HIGH_PASS)
		{
			alFilteri(m_filter, AL_FILTER_TYPE, AL_FILTER_HIGHPASS); CHECK_AL_ERROR
			alFilterf(m_filter, AL_HIGHPASS_GAIN, m_list.gain); CHECK_AL_ERROR
			alFilterf(m_filter, AL_HIGHPASS_GAINLF, m_list.low_freq_gain); CHECK_AL_ERROR
		}
	}

	///////////////////////Source///////////////////////

	Source::Source()
	{
		alGenSources(1, &m_source);
	}
	Source::~Source()
	{
		alSourceStop(m_source);
		RemoveBuffer();
		RemoveEffect();
		RemoveDirectFilter();
		alDeleteSources(1, &m_source);
	}
	void Source::GeneralSetting(SourceSetting setting)
	{
		m_setting = setting;
		alSourcei(m_source, AL_SOURCE_RELATIVE, AL_FALSE);
		alSourcef(m_source, AL_ROLLOFF_FACTOR, 0.0f);
		alSourcef(m_source, AL_GAIN, m_setting.volumn);
		alSourcei(m_source, AL_LOOPING, m_setting.is_repeate ? AL_TRUE : AL_FALSE);
	}
	void Source::PhysicSetting(Source3DSetting setting)
	{
		m_3dSetting = setting;
		alSourcei(m_source, AL_SOURCE_RELATIVE, AL_FALSE);
		alSourcef(m_source, AL_ROLLOFF_FACTOR, m_3dSetting.rollOffFactor);
		alSourcef(m_source, AL_REFERENCE_DISTANCE, m_3dSetting.minDistance);
		alSourcef(m_source, AL_MAX_DISTANCE, m_3dSetting.maxDistance);
		alSource3f(m_source, AL_POSITION, m_3dSetting.Position.x, m_3dSetting.Position.y, m_3dSetting.Position.z);
		alSource3f(m_source, AL_VELOCITY, m_3dSetting.Velocity.x, m_3dSetting.Velocity.y, m_3dSetting.Velocity.z);
		alSourcef(m_source, AL_GAIN, m_setting.volumn);
		alSourcei(m_source, AL_LOOPING, m_setting.is_repeate ? AL_TRUE : AL_FALSE);
	}
	void Source::SetBuffer(Buffer* buffer)
	{
		if (!buffer)
		{
			LOG_ERROR_AL("buffer pointer is null!");
			return;
		}

		m_Buffer = buffer;
		alSourcei(m_source, AL_BUFFER, m_Buffer->GetID());

		bool isUse3DSound = m_Buffer->GetFormate() == AL_FORMAT_STEREO16 ? true : false;

		if (isUse3DSound)
		{
			alSourcei(m_source, AL_SOURCE_RELATIVE, AL_TRUE);
			alSourcef(m_source, AL_ROLLOFF_FACTOR, 0.0f);
			alSourcef(m_source, AL_GAIN, m_setting.volumn);
			alSourcei(m_source, AL_LOOPING, m_setting.is_repeate ? AL_TRUE : AL_FALSE);
		}
		else
		{
			alSourcei(m_source, AL_SOURCE_RELATIVE, AL_FALSE);
			alSourcef(m_source, AL_ROLLOFF_FACTOR, m_3dSetting.rollOffFactor);
			alSourcef(m_source, AL_REFERENCE_DISTANCE, m_3dSetting.minDistance);
			alSourcef(m_source, AL_MAX_DISTANCE, m_3dSetting.maxDistance);
			alSource3f(m_source, AL_POSITION, m_3dSetting.Position.x, m_3dSetting.Position.y, m_3dSetting.Position.z);
			alSource3f(m_source, AL_VELOCITY, m_3dSetting.Velocity.x, m_3dSetting.Velocity.y, m_3dSetting.Velocity.z);
			alSourcef(m_source, AL_GAIN, m_setting.volumn);
			alSourcei(m_source, AL_LOOPING, m_setting.is_repeate ? AL_TRUE : AL_FALSE);
		}
	}
	void Source::SetEffect(Effect* effect, Filter* filter)
	{
		m_effect = effect;
		m_filter = filter;

		alSource3i(m_source, AL_AUXILIARY_SEND_FILTER, m_effect->GetSlotID(), 0, (m_filter ? m_filter->GetID() : AL_FILTER_NULL)); CHECK_AL_ERROR
	}
	void Source::SetDirectFilter(Filter* filter)
	{
		m_filter_direct = filter;
		alSourcei(m_source, AL_DIRECT_FILTER, m_filter_direct->GetID());
	}
	void Source::RemoveBuffer()
	{
		m_Buffer = nullptr;
		alSourcei(m_source, AL_BUFFER, 0);
	}
	void Source::RemoveEffect()
	{
		m_effect = nullptr;
		m_filter = nullptr;
		alSource3i(m_source, AL_AUXILIARY_SEND_FILTER, 0, AL_EFFECTSLOT_NULL, AL_FILTER_NULL);
	}
	void Source::RemoveDirectFilter()
	{
		m_filter_direct = nullptr;
		alSourcei(m_source, AL_DIRECT_FILTER, AL_FILTER_NULL);
	}
	SourceStatus Source::GetStatus() const
	{
		return m_Status;
	}
	void Source::UpdataStatus()
	{
		ALint status;
		alGetSourcei(m_source, AL_SOURCE_STATE, &status);
		switch (status)
		{
		case AL_INITIAL:
			m_Status = SourceStatus::Inital;
			break;
		case AL_PLAYING:
			m_Status = SourceStatus::Playing;
			break;
		case AL_PAUSED:
			m_Status = SourceStatus::Paused;
			break;
		case AL_STOPPED:
			m_Status = SourceStatus::Stop;
			break;
		default:
			m_Status = SourceStatus::Unknow;
			break;
		}
	}
	void Source::Start()
	{
		alSourceRewind(m_source);
		alSourcePlay(m_source);
	}
	void Source::Pause()
	{
		alSourcePause(m_source);
	}
	void Source::Resume()
	{
		if (m_Status == SourceStatus::Paused)
			alSourcePlay(m_source);
	}
	void Source::Stop()
	{
		alSourceStop(m_source);
		m_Status = SourceStatus::Stop;
	}
}