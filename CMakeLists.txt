cmake_minimum_required(VERSION 3.15)
project(VoiceToText VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(portaudio CONFIG REQUIRED)

# Dear ImGui sources
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Whisper.cpp library
set(WHISPER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/whisper.cpp)
add_library(whisper SHARED IMPORTED)
set_target_properties(whisper PROPERTIES
    IMPORTED_LOCATION ${WHISPER_DIR}/build/src/libwhisper.dylib
)

# Clip library
set(CLIP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/clip)
add_library(clip STATIC IMPORTED)
set_target_properties(clip PROPERTIES
    IMPORTED_LOCATION ${CLIP_DIR}/build/libclip.a
)

# Application sources
set(SOURCES
    src/main.cpp
    src/audio_recorder.cpp
    src/speech_recognizer.cpp
    src/ui_manager.cpp
    ${IMGUI_SOURCES}
)

add_executable(voice_to_text ${SOURCES})

target_include_directories(voice_to_text PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${WHISPER_DIR}/include
    ${WHISPER_DIR}/ggml/include
    ${CLIP_DIR}
)

target_link_libraries(voice_to_text PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    OpenGL::GL
    portaudio_static
    clip
    whisper
)

# macOS specific settings
if(APPLE)
    # Set Info.plist for microphone permissions
    set_target_properties(voice_to_text PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    )
    
    target_link_libraries(voice_to_text PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework CoreAudio"
        "-framework AudioToolbox"
        "-framework Accelerate"
    )
endif()

# Copy model file to build directory
add_custom_command(TARGET voice_to_text POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/models
    $<TARGET_FILE_DIR:voice_to_text>/models
)

