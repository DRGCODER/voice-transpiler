#!/bin/bash

# Voice-to-Text Application Setup Script

set -e

echo "=========================================="
echo "Voice-to-Text Application Setup"
echo "=========================================="
echo ""

# Check if vcpkg is installed
if [ -z "$VCPKG_ROOT" ]; then
    echo "❌ VCPKG_ROOT not set. Please install vcpkg first:"
    echo "   cd ~"
    echo "   git clone https://github.com/Microsoft/vcpkg.git"
    echo "   cd vcpkg"
    echo "   ./bootstrap-vcpkg.sh"
    echo "   export VCPKG_ROOT=~/vcpkg"
    echo "   export PATH=\$VCPKG_ROOT:\$PATH"
    exit 1
fi

echo "✓ vcpkg found at: $VCPKG_ROOT"
echo ""

# Install dependencies
echo "📦 Installing dependencies via vcpkg..."
$VCPKG_ROOT/vcpkg install portaudio sdl2

echo ""
echo "✓ Dependencies installed"
echo ""

# Clone and build whisper.cpp
if [ ! -d "external/whisper.cpp" ]; then
    echo "📥 Cloning whisper.cpp..."
    mkdir -p external
    cd external
    git clone https://github.com/ggerganov/whisper.cpp.git
    cd ..
fi

echo "🔨 Building whisper.cpp..."
cd external/whisper.cpp
# Find and add vcpkg's cmake to PATH
CMAKE_BIN=$(find $VCPKG_ROOT/downloads/tools -name cmake -type f 2>/dev/null | grep "CMake.app/Contents/bin/cmake" | head -1)
if [ -n "$CMAKE_BIN" ]; then
    export PATH="$(dirname $CMAKE_BIN):$PATH"
fi
make
cd ../..

echo "✓ whisper.cpp built"
echo ""

# Clone Dear ImGui
if [ ! -d "external/imgui" ]; then
    echo "📥 Cloning Dear ImGui..."
    cd external
    git clone https://github.com/ocornut/imgui.git
    cd ..
fi

echo "✓ Dear ImGui downloaded"
echo ""

# Clone and build clip library
if [ ! -d "external/clip" ]; then
    echo "📥 Cloning clip library..."
    cd external
    git clone https://github.com/dacap/clip.git
    cd ..
fi

echo "🔨 Building clip library..."
cd external/clip
mkdir -p build
cd build
# Find and add vcpkg's cmake to PATH
CMAKE_BIN=$(find $VCPKG_ROOT/downloads/tools -name cmake -type f 2>/dev/null | grep "CMake.app/Contents/bin/cmake" | head -1)
if [ -n "$CMAKE_BIN" ]; then
    export PATH="$(dirname $CMAKE_BIN):$PATH"
fi
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
cd ../../..

echo "✓ clip library built"
echo ""

# Download Whisper model
mkdir -p models
if [ ! -f "models/ggml-tiny.bin" ]; then
    echo "📥 Downloading Whisper tiny model (~75MB)..."
    curl -L https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny.bin -o models/ggml-tiny.bin
    echo "✓ Model downloaded"
else
    echo "✓ Model already exists"
fi

echo ""
echo "=========================================="
echo "✅ Setup complete!"
echo "=========================================="
echo ""
echo "To build the application:"
echo "  mkdir build && cd build"
echo "  cmake .. -DCMAKE_TOOLCHAIN_FILE=\$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
echo "  cmake --build ."
echo ""
echo "To run:"
echo "  ./build/voice_to_text"
echo ""

