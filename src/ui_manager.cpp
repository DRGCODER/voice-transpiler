#include "ui_manager.hpp"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include <clip.h>
#include <iostream>

#if defined(__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #include <GL/gl.h>
#endif

UIManager::UIManager(const std::string& title, int width, int height)
    : window_(nullptr)
    , glContext_(nullptr)
    , imguiContext_(nullptr)
    , shouldClose_(false)
    , recording_(false)
    , processing_(false)
    , transcriptionText_("")
    , selectedDeviceIndex_(0)
    , gain_(5.0f) {

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        throw std::runtime_error(std::string("SDL initialization failed: ") + SDL_GetError());
    }

    // Setup OpenGL version
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    // Create window
    window_ = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (window_ == nullptr) {
        SDL_Quit();
        throw std::runtime_error(std::string("Failed to create window: ") + SDL_GetError());
    }

    // Create OpenGL context
    glContext_ = SDL_GL_CreateContext(window_);
    SDL_GL_MakeCurrent(window_, glContext_);
    SDL_GL_SetSwapInterval(1); // Enable vsync

    // Setup Dear ImGui
    IMGUI_CHECKVERSION();
    imguiContext_ = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup style
    setupStyle();

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForOpenGL(window_, glContext_);
    ImGui_ImplOpenGL3_Init("#version 150");

    std::cout << "UI initialized successfully" << std::endl;
}

UIManager::~UIManager() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext(imguiContext_);

    if (glContext_) {
        SDL_GL_DeleteContext(glContext_);
    }
    if (window_) {
        SDL_DestroyWindow(window_);
    }
    SDL_Quit();
}

void UIManager::setupStyle() {
    ImGui::StyleColorsDark();
    
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 5.0f;
    style.FrameRounding = 3.0f;
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 8);
    style.WindowPadding = ImVec2(15, 15);
}

void UIManager::setRecordingStatus(bool recording) {
    recording_ = recording;
}

void UIManager::setTranscriptionText(const std::string& text) {
    transcriptionText_ = text;
}

void UIManager::setProcessing(bool processing) {
    processing_ = processing;
}

void UIManager::setInputDevices(const std::vector<AudioDevice>& devices) {
    inputDevices_ = devices;
}

void UIManager::beginFrame() {
    // Poll events
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);
        if (event.type == SDL_QUIT) {
            shouldClose_ = true;
        }
        if (event.type == SDL_WINDOWEVENT && 
            event.window.event == SDL_WINDOWEVENT_CLOSE && 
            event.window.windowID == SDL_GetWindowID(window_)) {
            shouldClose_ = true;
        }
    }

    // Start ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void UIManager::render() {
    // Main window
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    
    ImGui::Begin("Voice to Text", nullptr, 
                 ImGuiWindowFlags_NoTitleBar | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoCollapse);

    // Title
    ImGui::PushFont(ImGui::GetFont());
    ImGui::Text("Voice to Text Application");
    ImGui::PopFont();
    ImGui::Separator();
    ImGui::Spacing();

    // Audio device selection
    ImGui::Text("Audio Input Device:");
    ImGui::SameLine();
    if (!inputDevices_.empty()) {
        std::string currentDevice = selectedDeviceIndex_ < (int)inputDevices_.size() 
            ? inputDevices_[selectedDeviceIndex_].name 
            : "Select device...";
        
        if (ImGui::BeginCombo("##device", currentDevice.c_str())) {
            for (size_t i = 0; i < inputDevices_.size(); i++) {
                bool isSelected = (selectedDeviceIndex_ == (int)i);
                if (ImGui::Selectable(inputDevices_[i].name.c_str(), isSelected)) {
                    selectedDeviceIndex_ = i;
                    if (onDeviceChanged_) {
                        onDeviceChanged_(inputDevices_[i].index);
                    }
                }
                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
    }
    
    ImGui::Spacing();
    
    // Gain control
    ImGui::Text("Microphone Gain:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    if (ImGui::SliderFloat("##gain", &gain_, 1.0f, 10.0f, "%.1fx")) {
        if (onGainChanged_) {
            onGainChanged_(gain_);
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Recording controls
    ImGui::Text("Recording Controls:");
    ImGui::Spacing();

    // Start Recording button
    ImGui::BeginDisabled(recording_ || processing_);
    if (ImGui::Button("Start Recording", ImVec2(150, 40))) {
        if (onStartRecording_) {
            onStartRecording_();
        }
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    // Stop Recording button
    ImGui::BeginDisabled(!recording_ || processing_);
    if (ImGui::Button("Stop Recording", ImVec2(150, 40))) {
        if (onStopRecording_) {
            onStopRecording_();
        }
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    // Recording status indicator
    if (recording_) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
        ImGui::Text("● Recording...");
        ImGui::PopStyleColor();
    } else if (processing_) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
        ImGui::Text("⏳ Transcribing...");
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
        ImGui::Text("○ Ready");
        ImGui::PopStyleColor();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Transcription text area
    ImGui::Text("Transcription:");
    ImGui::Spacing();
    
    ImVec2 textSize = ImVec2(-1, ImGui::GetContentRegionAvail().y - 60);
    ImGui::InputTextMultiline("##transcription", 
                              const_cast<char*>(transcriptionText_.c_str()), 
                              transcriptionText_.size() + 1,
                              textSize,
                              ImGuiInputTextFlags_ReadOnly);

    ImGui::Spacing();

    // Copy button
    ImGui::BeginDisabled(transcriptionText_.empty());
    if (ImGui::Button("Copy Text", ImVec2(150, 40))) {
        if (onCopyText_) {
            onCopyText_();
        }
    }
    ImGui::EndDisabled();

    ImGui::End();
}

void UIManager::endFrame() {
    // Rendering
    ImGui::Render();
    ImGuiIO& io = ImGui::GetIO();
    glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window_);
}

