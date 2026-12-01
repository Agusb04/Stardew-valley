#include "client/audio/AudioDevice.h"

#include <SDL.h>
#include <SDL_mixer.h>

#include <iostream>

namespace {
constexpr int AUDIO_FREQUENCY = 44100;
constexpr int AUDIO_CHANNELS = 2;
constexpr int AUDIO_CHUNK_SIZE = 2048;
}  // namespace

AudioDevice::AudioDevice() {
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            std::cerr << "No se pudo inicializar SDL audio: " << SDL_GetError() << std::endl;
            return;
        }
        initializedAudioSubsystem = true;
    }

    if (Mix_OpenAudio(AUDIO_FREQUENCY, MIX_DEFAULT_FORMAT, AUDIO_CHANNELS, AUDIO_CHUNK_SIZE) != 0) {
        std::cerr << "No se pudo inicializar SDL_mixer: " << Mix_GetError() << std::endl;
        if (initializedAudioSubsystem) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            initializedAudioSubsystem = false;
        }
        return;
    }

    available = true;
}

AudioDevice::~AudioDevice() {
    if (available) {
        Mix_CloseAudio();
    }
    if (initializedAudioSubsystem) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

void AudioDevice::haltPlayback() const {
    if (available) {
        Mix_HaltMusic();
        Mix_HaltChannel(-1);
    }
}
