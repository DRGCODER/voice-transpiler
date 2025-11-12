#!/bin/bash

# Voice to Text App - Distribution Package Script
# This script creates a standalone macOS app bundle ready for distribution

set -e  # Exit on error

echo "=========================================="
echo "Voice to Text App - Packaging Script"
echo "=========================================="

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Directories
BUILD_DIR="build"
APP_NAME="VoiceToText"
APP_BUNDLE="${BUILD_DIR}/voice_to_text.app"
FRAMEWORKS_DIR="${APP_BUNDLE}/Contents/Frameworks"
RESOURCES_DIR="${APP_BUNDLE}/Contents/Resources"
DIST_DIR="dist"
DMG_NAME="${APP_NAME}.dmg"

echo -e "${BLUE}Step 1: Building the application...${NC}"
cd ${BUILD_DIR}
export VCPKG_ROOT=~/vcpkg
export PATH="$VCPKG_ROOT/downloads/tools/cmake-3.30.1-osx/cmake-3.30.1-macos-universal/CMake.app/Contents/bin:$PATH"
cmake --build . --config Release
cd ..

echo -e "${GREEN}✓ Build complete${NC}"

echo -e "${BLUE}Step 2: Creating Frameworks directory...${NC}"
mkdir -p "${FRAMEWORKS_DIR}"
mkdir -p "${RESOURCES_DIR}/models"

echo -e "${GREEN}✓ Directories created${NC}"

echo -e "${BLUE}Step 3: Copying dynamic libraries...${NC}"
# Copy whisper dylib
cp -P external/whisper.cpp/build/src/libwhisper.1.dylib "${FRAMEWORKS_DIR}/"
cp -P external/whisper.cpp/build/src/libwhisper.1.8.2.dylib "${FRAMEWORKS_DIR}/"

echo -e "${GREEN}✓ Libraries copied${NC}"

echo -e "${BLUE}Step 4: Updating library paths...${NC}"
# Update rpath in the executable
install_name_tool -add_rpath @executable_path/../Frameworks "${APP_BUNDLE}/Contents/MacOS/voice_to_text" 2>/dev/null || true

# Change the library reference to use @rpath
install_name_tool -change @rpath/libwhisper.1.dylib @rpath/libwhisper.1.dylib "${APP_BUNDLE}/Contents/MacOS/voice_to_text"

# Update the dylib's install name
install_name_tool -id @rpath/libwhisper.1.dylib "${FRAMEWORKS_DIR}/libwhisper.1.dylib"

echo -e "${GREEN}✓ Library paths updated${NC}"

echo -e "${BLUE}Step 5: Copying model files...${NC}"
cp models/ggml-tiny.bin "${RESOURCES_DIR}/models/"
if [ -f "models/ggml-base.bin" ]; then
    cp models/ggml-base.bin "${RESOURCES_DIR}/models/"
    echo "  - Copied ggml-base.bin"
fi
echo "  - Copied ggml-tiny.bin"

echo -e "${GREEN}✓ Models copied${NC}"

echo -e "${BLUE}Step 6: Updating Info.plist...${NC}"
# Update Info.plist with proper bundle info
/usr/libexec/PlistBuddy -c "Set :CFBundleName ${APP_NAME}" "${APP_BUNDLE}/Contents/Info.plist" 2>/dev/null || \
    /usr/libexec/PlistBuddy -c "Add :CFBundleName string ${APP_NAME}" "${APP_BUNDLE}/Contents/Info.plist"

/usr/libexec/PlistBuddy -c "Set :CFBundleDisplayName 'Voice to Text'" "${APP_BUNDLE}/Contents/Info.plist" 2>/dev/null || \
    /usr/libexec/PlistBuddy -c "Add :CFBundleDisplayName string 'Voice to Text'" "${APP_BUNDLE}/Contents/Info.plist"

echo -e "${GREEN}✓ Info.plist updated${NC}"

echo -e "${BLUE}Step 7: Verifying bundle...${NC}"
# Verify the app can find its libraries
otool -L "${APP_BUNDLE}/Contents/MacOS/voice_to_text" | grep -E "libwhisper|@rpath"

echo -e "${GREEN}✓ Bundle verified${NC}"

echo -e "${BLUE}Step 8: Creating distribution package...${NC}"
rm -rf "${DIST_DIR}"
mkdir -p "${DIST_DIR}"

# Copy the app bundle
cp -R "${APP_BUNDLE}" "${DIST_DIR}/"

# Create a README
cat > "${DIST_DIR}/README.txt" << 'EOF'
Voice to Text Application
==========================

Requirements:
- macOS 10.13 or later
- Microphone access (you'll be prompted on first run)

Installation:
1. Copy "voice_to_text.app" to your Applications folder
2. Right-click the app and select "Open" (first time only, due to macOS Gatekeeper)
3. Grant microphone permission when prompted

Usage:
1. Select your audio input device from the dropdown
2. Adjust microphone gain if needed (default: 5x)
3. Click "Start Recording" and speak clearly
4. Click "Stop Recording" when done
5. Wait a few seconds for transcription
6. Click "Copy to Clipboard" to copy the transcribed text

Models:
- tiny: Fast, good accuracy (default)
- base: Better accuracy, slightly slower (if included)

Support:
For issues or questions, check the documentation or source code.

Enjoy your voice-to-text app!
EOF

echo -e "${GREEN}✓ Distribution package created in ${DIST_DIR}/${NC}"

# Optional: Create a DMG
echo ""
read -p "Do you want to create a DMG file? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]
then
    echo -e "${BLUE}Step 9: Creating DMG...${NC}"
    
    rm -f "${DIST_DIR}/${DMG_NAME}"
    
    # Create DMG
    hdiutil create -volname "${APP_NAME}" \
                   -srcfolder "${DIST_DIR}" \
                   -ov -format UDZO \
                   "${DIST_DIR}/${DMG_NAME}"
    
    echo -e "${GREEN}✓ DMG created: ${DIST_DIR}/${DMG_NAME}${NC}"
fi

echo ""
echo "=========================================="
echo -e "${GREEN}Packaging Complete!${NC}"
echo "=========================================="
echo ""
echo "Your distributable app is in: ${DIST_DIR}/"
echo ""
echo "To distribute:"
echo "  1. Zip the 'dist' folder, or"
echo "  2. Share the DMG file (if created)"
echo ""
echo "Users can drag voice_to_text.app to their Applications folder!"
echo ""

