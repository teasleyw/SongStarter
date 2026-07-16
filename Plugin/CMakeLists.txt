cmake_minimum_required(VERSION 3.22)
project(SongStarter VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Core generator — no JUCE dependency; shared by the CLI and the plugin.
add_library(songstarter_core STATIC
  Core/DiscoNightGenerator.cpp
  Core/MidiFileWriter.cpp
  Core/SongBuilder.cpp)
target_include_directories(songstarter_core PUBLIC Core)

# Headless CLI for byte-comparing output against the C# app.
add_executable(songstarter_cli Cli/main.cpp)
target_link_libraries(songstarter_cli PRIVATE songstarter_core)

option(SONGSTARTER_BUILD_PLUGIN "Build the VST3 plugin (fetches JUCE)" ON)
if(SONGSTARTER_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.14
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)

  # COPY_PLUGIN_AFTER_BUILD installs to ~/Library/Audio/Plug-Ins/VST3 so
  # FL Studio picks it up on the next plugin scan.
  juce_add_plugin(SongStarterPlugin
    PRODUCT_NAME "SongStarter"
    COMPANY_NAME "SongStarter"
    BUNDLE_ID com.songstarter.songstarter
    PLUGIN_MANUFACTURER_CODE Sgst
    PLUGIN_CODE Sgs1
    FORMATS VST3
    VST3_CATEGORIES Instrument
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE)

  target_sources(SongStarterPlugin PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

  target_compile_definitions(SongStarterPlugin PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

  target_link_libraries(SongStarterPlugin
    PRIVATE
      songstarter_core
      juce::juce_audio_utils
    PUBLIC
      juce::juce_recommended_config_flags
      juce::juce_recommended_warning_flags)
endif()
