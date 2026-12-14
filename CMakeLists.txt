cmake_minimum_required(VERSION 3.22)

project(DonKeyAutoLimit VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(DonKeyAutoLimitAssets
    SOURCES
        assets/don-key-audio-logo.png
        assets/studio_chassis_bg.jpg
)

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(DonKeyAutoLimit
    COMPANY_NAME "Don - Key Audio"
    BUNDLE_ID "com.donkeyaudio.autolimit"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE DnKy
    PLUGIN_CODE DkAl
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Don - Key Auto Limit"
)

target_sources(DonKeyAutoLimit
    PRIVATE
        src/dsp/AutoLimiterEngine.cpp
        src/dsp/AutoLimiterEngine.h
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/ui/WaveformLimiterView.h
)

target_include_directories(DonKeyAutoLimit
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(DonKeyAutoLimit
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(DonKeyAutoLimit
    PRIVATE
        DonKeyAutoLimitAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

enable_testing()
add_executable(test_auto_limiter_dsp
    src/dsp/AutoLimiterEngine.cpp
    tests/test_auto_limiter_dsp.cpp
)
target_include_directories(test_auto_limiter_dsp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_test(NAME AutoLimiterDSPTests COMMAND test_auto_limiter_dsp)
