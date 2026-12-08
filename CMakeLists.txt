cmake_minimum_required(VERSION 3.22)
project(ZAAG_FORGE VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Existing ZAAG FORGE target. Its DSP and editor sources remain unchanged.
juce_add_plugin(ZAAG_FORGE
    COMPANY_NAME "Forge Audio"
    BUNDLE_ID com.forgeaudio.zaagforge
    PLUGIN_MANUFACTURER_CODE FgAu
    PLUGIN_CODE ZgFr
    FORMATS VST3
    PRODUCT_NAME "ZAAG FORGE"
    DESCRIPTION "Rawstyle / Zaag Kick Synthesizer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_generate_juce_header(ZAAG_FORGE)

target_sources(ZAAG_FORGE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)
target_compile_features(ZAAG_FORGE PRIVATE cxx_std_17)
target_compile_definitions(ZAAG_FORGE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(ZAAG_FORGE PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

# TIME//SHIFT is a separate instrument with its own processor, parameters and editor.
juce_add_binary_data(TIME_SHIFT_ASSETS
    SOURCES
        Assets/TIME-SHIFT/svg/background_tile.svg
        Assets/TIME-SHIFT/svg/panel_shell.svg
        Assets/TIME-SHIFT/svg/knob_48.svg
        Assets/TIME-SHIFT/svg/knob_64.svg
        Assets/TIME-SHIFT/svg/knob_88.svg
        Assets/TIME-SHIFT/svg/fader_rail.svg
        Assets/TIME-SHIFT/svg/fader_cap.svg
        Assets/TIME-SHIFT/svg/toggle_on.svg
        Assets/TIME-SHIFT/svg/toggle_off.svg
        Assets/TIME-SHIFT/svg/level_meter.svg
        Assets/TIME-SHIFT/svg/timeline_2000_2010.svg
        Assets/TIME-SHIFT/svg/section_header.svg
        Assets/TIME-SHIFT/svg/waveform_display.svg
        Assets/TIME-SHIFT/svg/wordmark.svg
)

juce_add_plugin(TIME_SHIFT
    COMPANY_NAME "Forge Audio"
    BUNDLE_ID com.forgeaudio.timeshift
    PLUGIN_MANUFACTURER_CODE FgAu
    PLUGIN_CODE TmSh
    FORMATS VST3
    PRODUCT_NAME "TIME-SHIFT"
    DESCRIPTION "Temporal Synthesizer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_generate_juce_header(TIME_SHIFT)

target_sources(TIME_SHIFT PRIVATE
    Source/TimeShift/TimeShiftProcessor.cpp
    Source/TimeShift/TimeShiftEditor.cpp
)
target_include_directories(TIME_SHIFT PRIVATE Source/TimeShift)
target_compile_features(TIME_SHIFT PRIVATE cxx_std_17)
target_compile_definitions(TIME_SHIFT PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(TIME_SHIFT PRIVATE
    TIME_SHIFT_ASSETS
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
