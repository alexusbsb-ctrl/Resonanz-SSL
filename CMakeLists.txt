cmake_minimum_required(VERSION 3.22)

project(ResonanzD274 VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RESONANZ_BUILD_TESTS "Build standalone C++ physics and DSP tests" ON)

if(RESONANZ_BUILD_TESTS)
  add_executable(ResonanzPhysicsTests Tests/PianoPhysicsTests.cpp)
  target_include_directories(ResonanzPhysicsTests PRIVATE Source)
  enable_testing()
  add_test(NAME PianoPhysicsTests COMMAND ResonanzPhysicsTests)
endif()

include(FetchContent)

FetchContent_Declare(
  JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(RESONANZ_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND RESONANZ_FORMATS AU)
endif()

juce_add_plugin(ResonanzD274
  COMPANY_NAME "Resonanz Audio"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Rsnz
  PLUGIN_CODE Rd27
  FORMATS ${RESONANZ_FORMATS}
  PRODUCT_NAME "Resonanz D-274"
  VST3_CATEGORIES Instrument Piano
)

target_sources(ResonanzD274
  PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

juce_add_binary_data(ResonanzAssets
  SOURCES
    Assets/stage_grand_piano.jpg
    Assets/stage_electric_piano.jpg
    Assets/stage_synth.jpg
    Assets/stage_harpsichord.jpg
    Assets/stage_mallets.jpg
)

target_include_directories(ResonanzD274 PRIVATE Source)

target_compile_definitions(ResonanzD274
  PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(ResonanzD274
  PRIVATE
    ResonanzAssets
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)