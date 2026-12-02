cmake_minimum_required(VERSION 3.22)
project(ZAAG_LOOPA VERSION 2.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ZAAG_LOOPA
    COMPANY_NAME "LoopA Audio"
    BUNDLE_ID com.forgeaudio.zaagforge
    PLUGIN_MANUFACTURER_CODE FgAu
    PLUGIN_CODE ZgFr
    FORMATS VST3
    PRODUCT_NAME "ZAAG LOOPA"
    DESCRIPTION "Modular Rawstyle / Zaag Kick Constructor"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_add_binary_data(ZAAG_LOOPAAssets
    SOURCES
        Source/Fonts/PirataOne-Regular.ttf
)

juce_generate_juce_header(ZAAG_LOOPA)

target_sources(ZAAG_LOOPA PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)
target_compile_features(ZAAG_LOOPA PRIVATE cxx_std_17)
target_compile_definitions(ZAAG_LOOPA PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(ZAAG_LOOPA PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    ZAAG_LOOPAAssets
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
