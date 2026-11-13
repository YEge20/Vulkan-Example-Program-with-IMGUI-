#include "audio_decoder.h"
#include "Logger.h"
#include <filesystem>
#include <cstring>

#define DR_WAV_IMPLEMENTATION
#include <dr_wav.h>

#define DR_MP3_IMPLEMENTATION
#include <dr_mp3.h>

bool LoadAudioData(const std::string& filePath, AudioPCMData& Out)
{
	std::string file_ext = std::filesystem::path(filePath).extension().string();
	for (auto& c : file_ext)
		c = tolower(c);

	Out.frameCount = 0;
	Out.sampleRate = 0;
	Out.channels = 0;
	Out.PCMData_16 = nullptr;

	if (file_ext == ".wav")
	{
		drwav wav;
		if (!drwav_init_file(&wav, filePath.c_str(), nullptr))
		{
			LOG_ERROR_AL("无法打开音频文件:{0}", filePath.c_str());
			return false;
		}
		Out.frameCount = wav.totalPCMFrameCount;
		Out.sampleRate = wav.sampleRate;
		Out.channels = wav.channels;
		Out.PCMData_16 = new int16_t[Out.frameCount * Out.channels];

		drwav_read_pcm_frames_s16(&wav, Out.frameCount, Out.PCMData_16);
		drwav_uninit(&wav);
		return true;
	}
	else if (file_ext == ".mp3")
	{
		drmp3 mp3;
		if (!drmp3_init_file(&mp3, filePath.c_str(), nullptr))
		{
			LOG_ERROR_AL("无法打开音频文件:{0}", filePath.c_str());
			return false;
		}
		Out.frameCount = drmp3_get_pcm_frame_count(&mp3);
		Out.sampleRate = mp3.sampleRate;
		Out.channels = mp3.channels;
		Out.PCMData_16 = new int16_t[Out.frameCount * Out.channels];
		drmp3_read_pcm_frames_s16(&mp3, Out.frameCount, Out.PCMData_16);
		drmp3_uninit(&mp3);
		return true;
	}
	LOG_ERROR_AL("不支持该音频文件，路径:{0}", filePath.c_str());
	return false;
}

void FreeAudioData(AudioPCMData& data)
{
	if (data.PCMData_16)
	{
		delete[] data.PCMData_16;
		data.PCMData_16 = nullptr;
	}
	data.frameCount = 0;
	data.sampleRate = 0;
	data.channels = 0;
}
