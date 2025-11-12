#include "audio_recorder.hpp"
#include <iostream>
#include <string>
#include <cmath>
#include <algorithm>

AudioRecorder::AudioRecorder(): stream_(nullptr), recording_(false), selectedDevice_(-1), gain_(5.0f) {
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        throw std::runtime_error(std::string("PortAudio initialization failed: ") + Pa_GetErrorText(err));
    }
    selectedDevice_ = Pa_GetDefaultInputDevice();
    std::cout << "\n=== Available Audio Input Devices ===" << std::endl;
    int numDevices = Pa_GetDeviceCount();
    for (int i = 0; i < numDevices; i++) {
        const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(i);
        if (deviceInfo->maxInputChannels > 0) {
            std::cout << "Device " << i << ": " << deviceInfo->name 
                     << " (Channels: " << deviceInfo->maxInputChannels 
                     << ", Sample Rate: " << deviceInfo->defaultSampleRate << " Hz)";
            if (i == Pa_GetDefaultInputDevice()) {
                std::cout << " [DEFAULT]";
            }
            std::cout << std::endl;
        }
    }
    std::cout << "==================================\n" << std::endl;
}

std::vector<AudioRecorder::AudioDevice> AudioRecorder::getInputDevices() const {
    std::vector<AudioDevice> devices;
    int numDevices = Pa_GetDeviceCount();
    for (int i = 0; i < numDevices; i++) {
        const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(i);
        if (deviceInfo->maxInputChannels > 0) {
            AudioDevice device;
            device.index = i;
            device.name = deviceInfo->name;
            device.channels = deviceInfo->maxInputChannels;
            device.sampleRate = deviceInfo->defaultSampleRate;
            devices.push_back(device);
        }
    }
    return devices;
}

AudioRecorder::~AudioRecorder() {
    if (recording_) {
        stopRecording();
    }
    Pa_Terminate();
}

int AudioRecorder::recordCallback(const void* inputBuffer, void* outputBuffer,
                                 unsigned long framesPerBuffer,
                                 const PaStreamCallbackTimeInfo* timeInfo,
                                 PaStreamCallbackFlags statusFlags,
                                 void* userData) {
    auto* recorder = static_cast<AudioRecorder*>(userData);
    const float* input = static_cast<const float*>(inputBuffer);
    if (input != nullptr) {
        float maxSample = 0.0f;
        for (unsigned long i = 0; i < framesPerBuffer * CHANNELS; i += CHANNELS) {
            float sample = input[i] * recorder->gain_;
            if (sample > 1.0f) sample = 1.0f;
            if (sample < -1.0f) sample = -1.0f;
            float absSample = std::abs(sample);
            if (absSample > maxSample) {
                maxSample = absSample;
            }
            recorder->audioBuffer_.push_back(sample);
        }
        static int callbackCount = 0;
        callbackCount++;
        if (callbackCount % 100 == 0) {
            std::cout << "Audio callback #" << callbackCount << " - Max sample: " << maxSample 
                     << " (gain: " << recorder->gain_ << "x)" << std::endl;
        }
    } else {
        std::cerr << "Warning: Received null input buffer in callback!" << std::endl;
    }
    if (statusFlags != 0) {
        std::cerr << "Audio callback status flags: " << statusFlags << std::endl;
    }
    return paContinue;
}

void AudioRecorder::startRecording() {
    if (recording_) {
        return;
    }
    audioBuffer_.clear();
    PaStreamParameters inputParameters;
    if (selectedDevice_ == paNoDevice || selectedDevice_ < 0) {
        throw std::runtime_error("No input device selected");
    }
    inputParameters.device = selectedDevice_;
    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(selectedDevice_);
    std::cout << "\n=== Selected Recording Device ===" << std::endl;
    std::cout << "Device name: " << deviceInfo->name << std::endl;
    std::cout << "Max input channels: " << deviceInfo->maxInputChannels << std::endl;
    std::cout << "Default sample rate: " << deviceInfo->defaultSampleRate << " Hz" << std::endl;
    std::cout << "================================\n" << std::endl;
    inputParameters.channelCount = CHANNELS;
    inputParameters.sampleFormat = paFloat32;
    inputParameters.suggestedLatency = deviceInfo->defaultLowInputLatency;
    inputParameters.hostApiSpecificStreamInfo = nullptr;
    double deviceSampleRate = deviceInfo->defaultSampleRate;
    std::cout << "Opening stream at device sample rate: " << deviceSampleRate << " Hz" << std::endl;
    PaError err = Pa_OpenStream(
        &stream_,
        &inputParameters,
        nullptr,
        deviceSampleRate,
        FRAMES_PER_BUFFER,
        paClipOff,
        recordCallback,
        this
    );
    if (err != paNoError) {
        throw std::runtime_error(std::string("Failed to open audio stream: ") + Pa_GetErrorText(err));
    }
    err = Pa_StartStream(stream_);
    if (err != paNoError) {
        Pa_CloseStream(stream_);
        throw std::runtime_error(std::string("Failed to start audio stream: ") + Pa_GetErrorText(err));
    }
    recording_ = true;
    std::cout << "Recording started..." << std::endl;
}

std::vector<float> AudioRecorder::resample(const std::vector<float>& input, double sourceRate, double targetRate) {
    if (input.empty()) return {};
    double ratio = targetRate / sourceRate;
    size_t outputSize = static_cast<size_t>(input.size() * ratio);
    std::vector<float> output(outputSize);
    for (size_t i = 0; i < outputSize; i++) {
        double srcIndex = i / ratio;
        size_t index1 = static_cast<size_t>(srcIndex);
        size_t index2 = std::min(index1 + 1, input.size() - 1);
        double frac = srcIndex - index1;
        output[i] = input[index1] * (1.0 - frac) + input[index2] * frac;
    }
    std::cout << "Resampled " << input.size() << " samples (" << sourceRate << " Hz) to " 
              << output.size() << " samples (" << targetRate << " Hz)" << std::endl;
    return output;
}

void AudioRecorder::stopRecording() {
    if (!recording_) {
        return;
    }
    PaError err = Pa_StopStream(stream_);
    if (err != paNoError) {
        std::cerr << "Failed to stop stream: " << Pa_GetErrorText(err) << std::endl;
    }
    const PaStreamInfo* streamInfo = Pa_GetStreamInfo(stream_);
    double actualSampleRate = streamInfo ? streamInfo->sampleRate : TARGET_SAMPLE_RATE;
    err = Pa_CloseStream(stream_);
    if (err != paNoError) {
        std::cerr << "Failed to close stream: " << Pa_GetErrorText(err) << std::endl;
    }
    recording_ = false;
    stream_ = nullptr;
    std::cout << "Recording stopped. Captured " << audioBuffer_.size() 
              << " samples at " << actualSampleRate << " Hz"
              << " (" << (audioBuffer_.size() / actualSampleRate) << " seconds)" << std::endl;
    if (actualSampleRate != TARGET_SAMPLE_RATE) {
        audioBuffer_ = resample(audioBuffer_, actualSampleRate, TARGET_SAMPLE_RATE);
    }
}