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
# Optional artwork pack. Run scripts/Install-ZaagAssets.ps1 with the PNG ZIP
# to populate Source/Assets; the project remains buildable without the pack.
set(ZAAG_LOOPA_ASSET_SOURCES
    Source/Fonts/PirataOne-Regular.ttf
)
set(ZAAG_LOOPA_VISUAL_ASSETS
    Source/Assets/background.png
    Source/Assets/logo.png
    Source/Assets/gravedigger.png
    Source/Assets/chain_trim.png
    Source/Assets/skull_large.png
    Source/Assets/angel_left.png
    Source/Assets/angel_right.png
)
set(ZAAG_LOOPA_HAVE_VISUAL_ASSETS TRUE)
foreach(asset IN LISTS ZAAG_LOOPA_VISUAL_ASSETS)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${asset}")
        set(ZAAG_LOOPA_HAVE_VISUAL_ASSETS FALSE)
    endif()
endforeach()
if(ZAAG_LOOPA_HAVE_VISUAL_ASSETS)
    list(APPEND ZAAG_LOOPA_ASSET_SOURCES ${ZAAG_LOOPA_VISUAL_ASSETS})
endif()
juce_add_binary_data(ZAAG_LOOPAAssets SOURCES ${ZAAG_LOOPA_ASSET_SOURCES})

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
    $<$<BOOL:${ZAAG_LOOPA_HAVE_VISUAL_ASSETS}>:ZAAG_HAS_VISUAL_ASSETS=1>
)
target_link_libraries(ZAAG_LOOPA PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    ZAAG_LOOPAAssets
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
