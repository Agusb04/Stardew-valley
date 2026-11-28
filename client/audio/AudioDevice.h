#ifndef CLIENT_AUDIO_AUDIODEVICE_H
#define CLIENT_AUDIO_AUDIODEVICE_H


class AudioDevice {
public:
    AudioDevice();
    ~AudioDevice();

    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;
    AudioDevice(AudioDevice&&) = delete;
    AudioDevice& operator=(AudioDevice&&) = delete;

    bool isAvailable() const { return available; }
    void haltPlayback() const;

private:
    bool available{false};
    bool initializedAudioSubsystem{false};
};

#endif  // CLIENT_AUDIO_AUDIODEVICE_H
