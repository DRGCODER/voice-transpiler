# Voice to Text Application

A simple desktop application that records audio from your microphone and transcribes it to text using OpenAI's Whisper model. Built with C++, Dear ImGui, and whisper.cpp.

## Features

- 🎤 Record audio from your microphone
- 🤖 Offline speech-to-text transcription using Whisper AI
- 💻 Simple and intuitive GUI
- 📋 Copy transcriptions to clipboard
- 🚀 Fast and lightweight

## Prerequisites

Before building, you need:

- **CMake** (3.15 or higher)
- **C++ Compiler** with C++17 support (Xcode Command Line Tools on macOS)
- **vcpkg** for dependency management
- **Git** for cloning repositories

### Install vcpkg

```bash
cd ~
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg
export PATH=$VCPKG_ROOT:$PATH
```

Add these exports to your `~/.zshrc` or `~/.bashrc`:
```bash
echo 'export VCPKG_ROOT=~/vcpkg' >> ~/.zshrc
echo 'export PATH=$VCPKG_ROOT:$PATH' >> ~/.zshrc
source ~/.zshrc
```

## Installation

### 1. Install Dependencies via vcpkg

```bash
vcpkg install portaudio sdl2 clip
```

### 2. Build whisper.cpp

```bash
cd /Users/dhurghamfaris/Development/voice-to-text-app/external
git clone https://github.com/ggerganov/whisper.cpp.git
cd whisper.cpp
make

# Build static library
make libwhisper.a
```

### 3. Download Dear ImGui

```bash
cd /Users/dhurghamfaris/Development/voice-to-text-app/external
git clone https://github.com/ocornut/imgui.git
```

### 4. Download Whisper Model

Download the tiny model (recommended for speed) or base model (better accuracy):

```bash
cd /Users/dhurghamfaris/Development/voice-to-text-app/models

# Tiny model (~75MB) - faster
curl -L https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny.bin -o ggml-tiny.bin

# OR Base model (~142MB) - more accurate
curl -L https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base.bin -o ggml-base.bin
```

## Building

```bash
cd /Users/dhurghamfaris/Development/voice-to-text-app
mkdir build && cd build

# Configure with vcpkg toolchain
cmake .. -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake

# Build
cmake --build .
```

## Running

```bash
cd build
./voice_to_text

# Or specify a different model
./voice_to_text ../models/ggml-base.bin
```

## Usage

1. **Start the application** - The main window will appear
2. **Click "Start Recording"** - Begin speaking into your microphone
3. **Click "Stop Recording"** - The app will transcribe your speech
4. **View transcription** - Text appears in the text area
5. **Click "Copy Text"** - Copy transcription to clipboard

## Troubleshooting

### Microphone Permissions on macOS

If you get microphone access errors:

1. Go to **System Preferences → Security & Privacy → Privacy → Microphone**
2. Add your terminal application (Terminal.app or iTerm.app)
3. Restart the terminal and run the application again

### PortAudio Errors

If you get "No default input device" error:
- Make sure your microphone is connected and set as default in System Preferences → Sound → Input
- Try restarting the application

### CMake Can't Find Dependencies

Make sure you're using the vcpkg toolchain file:
```bash
cmake .. -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```

### Whisper Model Not Found

Ensure the model file exists in the correct location:
```bash
ls -lh models/ggml-tiny.bin
```

## Performance

- **Tiny model**: Transcribes ~1 second per second of audio
- **Base model**: Transcribes ~0.5 seconds per second of audio
- Transcription runs in background thread (UI remains responsive)

## Project Structure

```
voice-to-text-app/
├── CMakeLists.txt          # Build configuration
├── include/                # Header files
│   ├── audio_recorder.hpp
│   ├── speech_recognizer.hpp
│   └── ui_manager.hpp
├── src/                    # Implementation files
│   ├── main.cpp
│   ├── audio_recorder.cpp
│   ├── speech_recognizer.cpp
│   └── ui_manager.cpp
├── external/               # Third-party libraries
│   ├── imgui/             # Dear ImGui
│   └── whisper.cpp/       # Whisper.cpp
├── models/                 # AI models
│   └── ggml-tiny.bin
└── README.md
```

## License

This project uses the following open-source libraries:
- **Whisper.cpp** - MIT License
- **PortAudio** - MIT-like License
- **Dear ImGui** - MIT License
- **SDL2** - zlib License
- **clip** - MIT License

## Credits

- OpenAI for the Whisper model
- ggerganov for whisper.cpp
- Omar Cornut for Dear ImGui

## Future Enhancements

- [ ] Save transcriptions to file
- [ ] Support for multiple languages
- [ ] Real-time transcription (streaming)
- [ ] Audio playback of recordings
- [ ] Keyboard shortcuts
- [ ] Dark/Light theme toggle

