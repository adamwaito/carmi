# CARMI as a plugin (VST3, AU MIDI effect, standalone app) for testing the
# firmware on a computer: the real engine and the real firmware UI (lib/engine,
# lib/ui), with the 320x240 screen drawn by softgfx::FbCanvas and shown in a
# WebView next to clickable keys and an encoder. See docs/plugin.md.
#
#   cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build plugin/build
#
# JUCE comes from CARMI_JUCE_DIR (a JUCE checkout, 8.0 or later).

cmake_minimum_required(VERSION 3.22)
project(CARMI_PLUGIN VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

set(CARMI_JUCE_DIR "$ENV{HOME}/Developer/JUCE" CACHE PATH "Path to a JUCE checkout")
if(NOT EXISTS "${CARMI_JUCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "JUCE not found at ${CARMI_JUCE_DIR}. Pass -DCARMI_JUCE_DIR=/path/to/JUCE")
endif()
add_subdirectory("${CARMI_JUCE_DIR}" JUCE)

# --- the firmware's hardware-free code, unchanged --------------------------------
set(FW "${CMAKE_CURRENT_SOURCE_DIR}/../firmware/lib")
file(GLOB CARMI_CORE_SOURCES CONFIGURE_DEPENDS
  "${FW}/engine/src/engine/*.cpp"
  "${FW}/ui/src/ui/*.cpp"
  "${FW}/softgfx/src/softgfx/*.cpp"
  "${FW}/softgfx/src/softgfx/*.c")
add_library(carmi_core STATIC ${CARMI_CORE_SOURCES})
target_include_directories(carmi_core PUBLIC
  "${FW}/engine/src" "${FW}/ui/src" "${FW}/softgfx/src")
set_target_properties(carmi_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- the plugin -------------------------------------------------------------------
juce_add_plugin(CARMI
  PRODUCT_NAME "CARMI"
  COMPANY_NAME "CARMI"
  BUNDLE_ID "com.carmi.plugin"
  PLUGIN_MANUFACTURER_CODE Crmi
  PLUGIN_CODE Carp
  FORMATS VST3 AU Standalone
  IS_SYNTH FALSE
  IS_MIDI_EFFECT TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  NEEDS_WEB_BROWSER TRUE
  VST3_CATEGORIES Fx Tools
  COPY_PLUGIN_AFTER_BUILD TRUE)

juce_add_binary_data(CARMI_WebUI SOURCES Source/ui/index.html)

target_sources(CARMI PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(CARMI PUBLIC
  JUCE_WEB_BROWSER=1
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CARMI
  PRIVATE
    carmi_core
    CARMI_WebUI
    juce::juce_audio_utils
    juce::juce_gui_extra
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# --- headless checks of the processor (no host needed) --------------------------
#   cmake --build plugin/build --target CARMI_Check && plugin/build/CARMI_Check_artefacts/Release/CARMI_Check
juce_add_console_app(CARMI_Check PRODUCT_NAME "CARMI_Check")
target_sources(CARMI_Check PRIVATE
  Check/check_main.cpp
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)
target_include_directories(CARMI_Check PRIVATE Source)
target_compile_definitions(CARMI_Check PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0)
target_link_libraries(CARMI_Check PRIVATE
  carmi_core CARMI_WebUI
  juce::juce_audio_utils juce::juce_gui_extra
  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
