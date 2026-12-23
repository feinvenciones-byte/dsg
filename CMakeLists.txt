cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(Expericiencia VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Expericiencia
    PRODUCT_NAME "Expericiencia"
    COMPANY_NAME "Alejandro Feijoo"
    PLUGIN_MANUFACTURER_CODE Afei
    PLUGIN_CODE Expc
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    VST3_CATEGORIES Fx)
target_sources(Expericiencia PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Expericiencia PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
if(MSVC)
    target_compile_options(Expericiencia PUBLIC /utf-8)
endif()
target_link_libraries(Expericiencia PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
