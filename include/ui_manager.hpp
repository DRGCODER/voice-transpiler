#pragma once

#include <string>
#include <vector>
#include <functional>
#include <SDL.h>

struct ImGuiContext;
struct AudioDevice {
    int index;
    std::string name;
};

class UIManager {
public:
    UIManager(const std::string& title, int width, int height);
    ~UIManager();
    UIManager(const UIManager&) = delete;
    UIManager& operator=(const UIManager&) = delete;
    void setRecordingStatus(bool recording);
    void setTranscriptionText(const std::string& text);
    void setProcessing(bool processing);
    void setInputDevices(const std::vector<AudioDevice>& devices);
    void setSelectedDevice(int deviceIndex) { selectedDeviceIndex_ = deviceIndex; }
    void setGain(float gain) { gain_ = gain; }
    void setOnStartRecording(std::function<void()> callback) { onStartRecording_ = callback; }
    void setOnStopRecording(std::function<void()> callback) { onStopRecording_ = callback; }
    void setOnCopyText(std::function<void()> callback) { onCopyText_ = callback; }
    void setOnDeviceChanged(std::function<void(int)> callback) { onDeviceChanged_ = callback; }
    void setOnGainChanged(std::function<void(float)> callback) { onGainChanged_ = callback; }
    bool shouldClose() const { return shouldClose_; }
    void beginFrame();
    void render();
    void endFrame();
    std::string getTranscriptionText() const { return transcriptionText_; }

private:
    void setupStyle();
    SDL_Window* window_;
    SDL_GLContext glContext_;
    ImGuiContext* imguiContext_;
    bool shouldClose_;
    bool recording_;
    bool processing_;
    std::string transcriptionText_;
    std::vector<AudioDevice> inputDevices_;
    int selectedDeviceIndex_;
    float gain_;
    std::function<void()> onStartRecording_;
    std::function<void()> onStopRecording_;
    std::function<void()> onCopyText_;
    std::function<void(int)> onDeviceChanged_;
    std::function<void(float)> onGainChanged_;
};

