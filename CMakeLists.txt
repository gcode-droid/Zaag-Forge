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
# Embed the two approved header artworks under stable JUCE BinaryData names.
set(ZAAG_LOOPA_GENERATED_ASSET_DIR "${CMAKE_CURRENT_BINARY_DIR}/zaag_embedded_assets")
file(MAKE_DIRECTORY "${ZAAG_LOOPA_GENERATED_ASSET_DIR}")
configure_file(Source/Assets/01_zaag_loopa_logo.png
               "${ZAAG_LOOPA_GENERATED_ASSET_DIR}/logo.png" COPYONLY)
configure_file(Source/Assets/02_gravedigger_character.png
               "${ZAAG_LOOPA_GENERATED_ASSET_DIR}/gravedigger.png" COPYONLY)

juce_add_binary_data(ZAAG_LOOPAAssets
    SOURCES
        Source/Fonts/PirataOne-Regular.ttf
        "${ZAAG_LOOPA_GENERATED_ASSET_DIR}/logo.png"
        "${ZAAG_LOOPA_GENERATED_ASSET_DIR}/gravedigger.png"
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
