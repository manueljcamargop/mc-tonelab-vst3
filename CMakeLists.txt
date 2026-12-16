cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build Universal Binary for macOS" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version" FORCE)
endif()

project(MCToneLab VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(MCToneLab
    COMPANY_NAME                "Don - Key Audio (Manuel Camargo)"
    COMPANY_WEBSITE             "https://github.com/manueljcamargop/mc-tonelab-vst3"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    "DKAu"
    PLUGIN_CODE                 "McTl"
    BUNDLE_ID                   "com.donkeyaudio.DonKeyGuitarAmp"
    FORMATS                     ${PLUGIN_FORMATS}
    PRODUCT_NAME                "Don key Guitar Amp"
)

juce_add_binary_data(MCToneLabAssets SOURCES
    assets/don-key-audio-logo.png
    assets/images/logo_camargo.jpg
    assets/images/pedal_overdrive.jpg
    assets/images/pedal_fuzz.jpg
    assets/images/pedal_chorus.jpg
    assets/images/pedal_delay.jpg
    assets/images/cab_4x12.jpg
    assets/ir/cab_british_4x12_v30.wav
    assets/ir/cab_american_2x12_twin.wav
    assets/ir/cab_british_2x12_blue.wav
    assets/ir/cab_modern_4x12_g12t.wav
    assets/fonts/Montserrat-Bold.ttf
    assets/fonts/Inter-Regular.ttf
)

target_sources(MCToneLab PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

target_include_directories(MCToneLab PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(MCToneLab PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(MCToneLab
    PRIVATE
        MCToneLabAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
