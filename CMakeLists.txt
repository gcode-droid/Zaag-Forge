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

# Artwork is stored with descriptive source filenames. Copy it to stable,
# JUCE-friendly names in the build tree before embedding it in BinaryData.
set(ZAAG_LOOPA_ASSET_SOURCES
    Source/Fonts/PirataOne-Regular.ttf
)
set(ZAAG_LOOPA_VISUAL_ASSET_MAP
    "Source/Assets/00_cemetery_background.png|background.png"
    "Source/Assets/01_zaag_loopa_logo.png|logo.png"
    "Source/Assets/02_gravedigger_character.png|gravedigger.png"
    "Source/Assets/05_ornamental_chain_trim.png|chain_trim.png"
    "Source/Assets/30_skull_large.png|skull_large.png"
    "Source/Assets/34_angel_statue_left.png|angel_left.png"
    "Source/Assets/35_angel_statue_right.png|angel_right.png"
)
set(ZAAG_LOOPA_HAVE_VISUAL_ASSETS TRUE)
set(ZAAG_LOOPA_GENERATED_ASSET_DIR "${CMAKE_CURRENT_BINARY_DIR}/zaag_embedded_assets")
file(MAKE_DIRECTORY "${ZAAG_LOOPA_GENERATED_ASSET_DIR}")

foreach(asset_pair IN LISTS ZAAG_LOOPA_VISUAL_ASSET_MAP)
    string(REPLACE "|" ";" asset_parts "${asset_pair}")
    list(GET asset_parts 0 source_asset)
    list(GET asset_parts 1 embedded_name)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${source_asset}")
        set(ZAAG_LOOPA_HAVE_VISUAL_ASSETS FALSE)
    endif()
endforeach()

if(ZAAG_LOOPA_HAVE_VISUAL_ASSETS)
    foreach(asset_pair IN LISTS ZAAG_LOOPA_VISUAL_ASSET_MAP)
        string(REPLACE "|" ";" asset_parts "${asset_pair}")
        list(GET asset_parts 0 source_asset)
        list(GET asset_parts 1 embedded_name)
        set(embedded_asset "${ZAAG_LOOPA_GENERATED_ASSET_DIR}/${embedded_name}")
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${source_asset}" "${embedded_asset}" COPYONLY)
        list(APPEND ZAAG_LOOPA_ASSET_SOURCES "${embedded_asset}")
    endforeach()
else()
    message(WARNING "ZAAG LOOPA visual PNG pack is incomplete; building without optional artwork.")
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
