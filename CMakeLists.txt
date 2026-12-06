cmake_minimum_required(VERSION 3.22)
project(ResonanzSSL VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzSSL
  COMPANY_NAME "Resonanz Audio"
  PLUGIN_MANUFACTURER_CODE Rznz
  PLUGIN_CODE Rssl
  FORMATS VST3
  PRODUCT_NAME "Resonanz SSL"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE
  VST3_CATEGORIES Fx Dynamics EQ
  COPY_PLUGIN_AFTER_BUILD FALSE)

# Gera JuceHeader.h no diretório de build para os includes usados pelo projeto.
juce_generate_juce_header(ResonanzSSL)
target_sources(ResonanzSSL PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ResonanzSSL PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonanzSSL PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
