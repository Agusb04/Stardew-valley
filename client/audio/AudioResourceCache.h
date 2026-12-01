#ifndef CLIENT_AUDIO_AUDIORESOURCECACHE_H
#define CLIENT_AUDIO_AUDIORESOURCECACHE_H

#include <SDL_mixer.h>

#include <memory>
#include <string>
#include <unordered_map>

class AudioResourceCache {
public:
    Mix_Music* loadMusic(const std::string& path);
    Mix_Chunk* loadSound(const std::string& path);

private:
    struct MusicDeleter {
        void operator()(Mix_Music* music) const { Mix_FreeMusic(music); }
    };

    struct SoundDeleter {
        void operator()(Mix_Chunk* sound) const { Mix_FreeChunk(sound); }
    };

    using MusicPtr = std::unique_ptr<Mix_Music, MusicDeleter>;
    using SoundPtr = std::unique_ptr<Mix_Chunk, SoundDeleter>;
    std::unordered_map<std::string, MusicPtr> musicCache;
    std::unordered_map<std::string, SoundPtr> soundCache;
};

#endif  // CLIENT_AUDIO_AUDIORESOURCECACHE_H
