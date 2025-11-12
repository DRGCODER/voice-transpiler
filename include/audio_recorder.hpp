#pragma once

#include <vector>
#include <memory>
#include <stdexcept>
#include <portaudio.h>

class AudioRecorder {
public:
    AudioRecorder();
    ~AudioRecorder();
    AudioRecorder(const AudioRecorder&) = delete;
    AudioRecorder& operator=(const AudioRecorder&) = delete;
    void startRecording();
    void stopRecording();
    bool isRecording() const { return recording_; }
    std::vector<float> getAudioBuffer() const { return audioBuffer_; }
    struct AudioDevice {
        int index;
        std::string name;
        int channels;
        double sampleRate;
    };
    std::vector<AudioDevice> getInputDevices() const;
    void setInputDevice(int deviceIndex) { selectedDevice_ = deviceIndex; }
    void setGain(float gain) { gain_ = gain; }

private:
    static int recordCallback(const void* inputBuffer, void* outputBuffer,
                            unsigned long framesPerBuffer,
                            const PaStreamCallbackTimeInfo* timeInfo,
                            PaStreamCallbackFlags statusFlags,
                            void* userData);
    PaStream* stream_;
    bool recording_;
    std::vector<float> audioBuffer_;
    int selectedDevice_;
    float gain_;
    static std::vector<float> resample(const std::vector<float>& input, double sourceRate, double targetRate);
    static constexpr int TARGET_SAMPLE_RATE = 16000;
    static constexpr int CHANNELS = 2;
    static constexpr int FRAMES_PER_BUFFER = 1024;
};

