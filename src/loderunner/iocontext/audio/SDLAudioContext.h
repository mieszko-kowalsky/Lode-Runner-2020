#ifndef SDLAUDIO_H
#define SDLAUDIO_H

#include "AudioContext.h"
#include <SDL.h>
#include <iostream>

class SDLAudioContext : public AudioContext {
	char** pcmout = nullptr;
	SDL_AudioDeviceID dev = 0;

	static void audioCallback(void* userdata, Uint8* stream, int len) {
		auto* self = static_cast<SDLAudioContext*>(userdata);
		short* out = reinterpret_cast<short*>(stream);
		int nFrames = len / (CHANNEL_COUNT * sizeof(short));
		int s = 0;

		for (auto& af : self->audioFiles) {
			if (af->getPlayStatus() == AudioStatus::playing) {
				if (af->readNextBuffer(self->pcmout[s], len) == 0)
					af->stopAndRewind();
				s++;
			}
		}
		for (int i = 0; i < nFrames; i++) {
			for (int j = 0; j < CHANNEL_COUNT; j++) {
				short dataOut = 0;
				for (int k = 0; k < s; k++)
					dataOut += (short(self->pcmout[k][2 * CHANNEL_COUNT * i + 2 * j] << 8) + self->pcmout[k][2 * CHANNEL_COUNT * i + 2 * j + 1]) / s;
				*out++ = dataOut / 8;
			}
		}
	}
public:
	void initialize() override {
		if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) return;
		pcmout = new char*[audioFileNames.size()];
		for (size_t i = 0; i < audioFileNames.size(); i++)
			pcmout[i] = new char[FRAMES_PER_BUFFER * CHANNEL_COUNT * 2];
		openAudioFiles();

		SDL_AudioSpec want{};
		want.freq = SAMPLE_RATE;
		want.format = AUDIO_S16LSB;
		want.channels = CHANNEL_COUNT;
		want.samples = FRAMES_PER_BUFFER;
		want.callback = audioCallback;
		want.userdata = this;

		dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
		if (dev > 0) SDL_PauseAudioDevice(dev, 0);
	}
	void terminate() override {
		if (dev > 0) SDL_CloseAudioDevice(dev);
		
		for (size_t i = 0; i < audioFileNames.size(); i++) delete[] pcmout[i];
		delete[] pcmout;
	}
};
#endif
