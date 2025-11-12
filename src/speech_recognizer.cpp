#include "speech_recognizer.hpp"
#include "whisper.h"
#include <iostream>
#include <cmath>
#include <algorithm>

SpeechRecognizer::SpeechRecognizer(const std::string& modelPath)
    : ctx_(nullptr) {
    
    std::cout << "Loading Whisper model from: " << modelPath << std::endl;
    
    // Use the new API with default parameters
    struct whisper_context_params cparams = whisper_context_default_params();
    cparams.use_gpu = false;  // Disable GPU - Intel Mac Metal has decoder issues
    
    ctx_ = whisper_init_from_file_with_params(modelPath.c_str(), cparams);
    
    if (ctx_ == nullptr) {
        throw std::runtime_error("Failed to load Whisper model from: " + modelPath);
    }
    
    std::cout << "Whisper model loaded successfully" << std::endl;
}

SpeechRecognizer::~SpeechRecognizer() {
    if (ctx_ != nullptr) {
        whisper_free(ctx_);
    }
}

std::string SpeechRecognizer::transcribe(const std::vector<float>& audioData) {
    if (ctx_ == nullptr) {
        throw std::runtime_error("Speech recognizer not initialized");
    }

    if (audioData.empty()) {
        return "";
    }

    std::cout << "Starting transcription of " << audioData.size() << " samples..." << std::endl;
    
    // Calculate audio statistics for debugging
    float max_val = 0.0f;
    float avg_val = 0.0f;
    int nonZeroCount = 0;
    for (float sample : audioData) {
        float abs_val = std::abs(sample);
        max_val = std::max(max_val, abs_val);
        avg_val += abs_val;
        if (abs_val > 0.001f) nonZeroCount++;
    }
    avg_val /= audioData.size();
    std::cout << "Audio stats - Max: " << max_val << ", Avg: " << avg_val 
              << ", Non-zero samples: " << nonZeroCount << "/" << audioData.size() << std::endl;
    
    // If audio is too quiet or mostly silent, warn the user
    if (max_val < 0.01f) {
        std::cout << "WARNING: Audio signal is very weak (max < 0.01). Microphone might be muted or permissions denied." << std::endl;
        return "Error: Audio signal too weak. Check microphone permissions and volume.";
    }
    
    if (nonZeroCount < audioData.size() * 0.1) {
        std::cout << "WARNING: Most samples are zero. Microphone may not be working." << std::endl;
        return "Error: No audio detected. Check microphone connection and permissions.";
    }

    // Set up whisper parameters (mimicking the CLI example's approach)
    whisper_full_params params = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    
    // Basic configuration
    params.language = "en";
    params.translate = false;
    params.n_threads = 4;
    
    // Output settings
    params.print_progress = true;
    params.print_realtime = false;  // Set to false like CLI
    params.print_timestamps = true;
    params.print_special = false;  // Don't print special tokens
    
    // DISABLE ALL FILTERING to force transcription
    params.no_speech_thold = 1.01f;  // > 1.0 disables VAD completely
    params.entropy_thold = 100.0f;  // Disable entropy filtering
    params.logprob_thold = -100.0f;  // Disable log probability filtering
    
    // Other settings
    params.token_timestamps = false;
    params.max_len = 0;
    params.audio_ctx = 0;
    params.single_segment = false;
    params.suppress_blank = false;
    params.temperature = 0.0f;
    params.initial_prompt = nullptr;
    
    std::cout << "Whisper configured - Processing " << (audioData.size() / 16000.0) << " seconds of audio..." << std::endl;

    // Run the model (using whisper_full_parallel with 1 processor like the CLI example)
    std::cout << "Running Whisper model with whisper_full_parallel..." << std::endl;
    int result = whisper_full_parallel(ctx_, params, audioData.data(), audioData.size(), 1);
    std::cout << "Whisper model finished with result code: " << result << std::endl;
    
    if (result != 0) {
        throw std::runtime_error("Whisper transcription failed with error code: " + std::to_string(result));
    }

    // Extract transcribed text
    std::string transcription;
    const int n_segments = whisper_full_n_segments(ctx_);
    
    std::cout << "Transcription complete. Found " << n_segments << " segments." << std::endl;
    
    // Helper function to remove special tokens from text
    auto removeSpecialTokens = [](std::string text) -> std::string {
        // Remove Whisper special tokens: [_TT_xxxx], [_BEG_], [_PREV_], etc.
        size_t pos = 0;
        while ((pos = text.find("[_", pos)) != std::string::npos) {
            size_t endPos = text.find("]", pos);
            if (endPos != std::string::npos) {
                text.erase(pos, endPos - pos + 1);
            } else {
                break;
            }
        }
        return text;
    };
    
    for (int i = 0; i < n_segments; ++i) {
        const char* text = whisper_full_get_segment_text(ctx_, i);
        if (text != nullptr) {
            std::string segmentText(text);
            std::cout << "Segment " << i << ": " << segmentText << std::endl;
            
            // Remove special tokens from the segment
            std::string cleanedText = removeSpecialTokens(segmentText);
            
            // Only add if there's actual text after cleaning
            if (!cleanedText.empty()) {
                // Check if it's not just whitespace
                bool hasContent = false;
                for (char c : cleanedText) {
                    if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
                        hasContent = true;
                        break;
                    }
                }
                
                if (hasContent) {
                    transcription += cleanedText;
                    std::cout << "  -> Cleaned text: " << cleanedText << std::endl;
                }
            }
        }
    }

    // Trim whitespace
    size_t start = transcription.find_first_not_of(" \t\n\r");
    size_t end = transcription.find_last_not_of(" \t\n\r");
    
    if (start != std::string::npos && end != std::string::npos) {
        transcription = transcription.substr(start, end - start + 1);
    }
    
    std::cout << "Final transcription: " << transcription << std::endl;
    
    // If transcription is still empty after filtering, provide helpful feedback
    if (transcription.empty()) {
        return "No speech detected. Please speak clearly into the microphone and try again.";
    }

    return transcription;
}

