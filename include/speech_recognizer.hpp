#pragma once

#include <string>
#include <vector>
#include <memory>
#include <stdexcept>


struct whisper_context;

class SpeechRecognizer {
public:
    explicit SpeechRecognizer(const std::string& modelPath);
    ~SpeechRecognizer();
    SpeechRecognizer(const SpeechRecognizer&) = delete;
    SpeechRecognizer& operator=(const SpeechRecognizer&) = delete;
    std::string transcribe(const std::vector<float>& audioData);
    bool isInitialized() const { return ctx_ != nullptr; }

private:
    whisper_context* ctx_;
};

