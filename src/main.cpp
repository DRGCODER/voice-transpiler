#include "audio_recorder.hpp"
#include "speech_recognizer.hpp"
#include "ui_manager.hpp"
#include <iostream>
#include <thread>
#include <future>
#include <clip.h>
#include <libgen.h>
#include <unistd.h>
#include <limits.h>
#include <fstream>
#include <cstring>
#include <mach-o/dyld.h>

// Helper function to get the path to resources within the app bundle
std::string getResourcePath(const std::string& resourceName) {
    char exePath[PATH_MAX];
    uint32_t size = sizeof(exePath);
    
    // Get the path to the executable
    if (_NSGetExecutablePath(exePath, &size) == 0) {
        // Make a copy since dirname modifies the string
        char exePathCopy[PATH_MAX];
        strncpy(exePathCopy, exePath, PATH_MAX);
        
        // Get the directory containing the executable
        char* exeDir = dirname(exePathCopy);
        
        // Resources are in Contents/Resources, and we're in Contents/MacOS
        std::string resourcesPath = std::string(exeDir) + "/../Resources/" + resourceName;
        
        // Check if file exists
        std::ifstream file(resourcesPath);
        if (file.good()) {
            return resourcesPath;
        }
    }
    
    // Fallback to relative path (for development)
    return resourceName;
}

int main(int argc, char* argv[]) {
    try {
        // Determine model path
        std::string modelPath;
        
        // Allow command line override
        if (argc > 1) {
            modelPath = argv[1];
        } else {
            // Try to find model in app bundle or development directory
            // Prefer tiny model (faster) over base model
            std::string tinyModel = getResourcePath("models/ggml-tiny.bin");
            std::ifstream tinyFile(tinyModel);
            if (tinyFile.good()) {
                modelPath = tinyModel;
            } else {
                // Fallback to base model
                modelPath = getResourcePath("models/ggml-base.bin");
            }
        }

        std::cout << "Voice to Text Application" << std::endl;
        std::cout << "=========================" << std::endl;
        std::cout << "Model path: " << modelPath << std::endl;

        // Initialize components
        AudioRecorder recorder;
        SpeechRecognizer recognizer(modelPath);
        UIManager ui("Voice to Text", 800, 600);

        std::cout << "All components initialized successfully" << std::endl;
        std::cout << "\nReady to start recording!" << std::endl;

        // Transcription state
        std::future<std::string> transcriptionFuture;
        bool transcriptionInProgress = false;

        // Setup UI callbacks
        ui.setOnStartRecording([&]() {
            std::cout << "\n[UI] Start Recording button clicked" << std::endl;
            try {
                recorder.startRecording();
                ui.setRecordingStatus(true);
            } catch (const std::exception& e) {
                std::cerr << "Error starting recording: " << e.what() << std::endl;
            }
        });

        ui.setOnStopRecording([&]() {
            std::cout << "[UI] Stop Recording button clicked" << std::endl;
            try {
                recorder.stopRecording();
                ui.setRecordingStatus(false);
                
                // Get audio buffer
                std::vector<float> audioBuffer = recorder.getAudioBuffer();
                
                if (audioBuffer.empty()) {
                    std::cout << "No audio captured" << std::endl;
                    ui.setTranscriptionText("No audio captured. Please try again.");
                    return;
                }

                // Start transcription in background thread
                ui.setProcessing(true);
                transcriptionInProgress = true;
                
                transcriptionFuture = std::async(std::launch::async, [&recognizer, audioBuffer]() {
                    try {
                        return recognizer.transcribe(audioBuffer);
                    } catch (const std::exception& e) {
                        return std::string("Transcription error: ") + e.what();
                    }
                });
                
            } catch (const std::exception& e) {
                std::cerr << "Error stopping recording: " << e.what() << std::endl;
            }
        });

        ui.setOnCopyText([&]() {
            std::cout << "[UI] Copy Text button clicked" << std::endl;
            std::string text = ui.getTranscriptionText();
            if (!text.empty()) {
                if (clip::set_text(text)) {
                    std::cout << "Text copied to clipboard successfully" << std::endl;
                } else {
                    std::cerr << "Failed to copy text to clipboard" << std::endl;
                }
            }
        });
        
        // Set up device selection callback
        ui.setOnDeviceChanged([&recorder](int deviceIndex) {
            std::cout << "[UI] Device changed to index: " << deviceIndex << std::endl;
            recorder.setInputDevice(deviceIndex);
        });
        
        // Set up gain callback
        ui.setOnGainChanged([&recorder](float gain) {
            std::cout << "[UI] Gain changed to: " << gain << "x" << std::endl;
            recorder.setGain(gain);
        });
        
        // Get and set available audio devices
        auto devices = recorder.getInputDevices();
        std::vector<AudioDevice> uiDevices;
        for (const auto& dev : devices) {
            AudioDevice uiDev;
            uiDev.index = dev.index;
            uiDev.name = dev.name;
            uiDevices.push_back(uiDev);
        }
        ui.setInputDevices(uiDevices);
        
        // Set initial gain to match UI default
        recorder.setGain(5.0f);
        ui.setGain(5.0f);

        // Main application loop
        while (!ui.shouldClose()) {
            // Check if transcription is complete
            if (transcriptionInProgress && 
                transcriptionFuture.valid() && 
                transcriptionFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
                
                std::string result = transcriptionFuture.get();
                std::cout << "Transcription result: " << result << std::endl;
                
                ui.setTranscriptionText(result);
                ui.setProcessing(false);
                transcriptionInProgress = false;
            }

            ui.beginFrame();
            ui.render();
            ui.endFrame();
        }

        std::cout << "\nApplication shutting down..." << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}

