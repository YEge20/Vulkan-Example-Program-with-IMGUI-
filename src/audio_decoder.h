#pragma once
#include <cstdint>
#include <string>

struct AudioPCMData {
	uint64_t frameCount;
	uint32_t sampleRate;
	uint32_t channels;
	int16_t* PCMData_16;
};
//加载音频数据
bool LoadAudioData(const std::string& filePath, AudioPCMData& Out);
//数据加载进音频系统后就记得手动卸载数据！
void FreeAudioData(AudioPCMData& data);