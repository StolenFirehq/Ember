# oddly — crush: lo-fi drive / bitcrusher. Spec: DESIGN.md.

# Headless / minimal dev machines without ALSA or JACK headers. Real builds keep this OFF so the
# Standalone has audio devices.
option(ODDLY_DISABLE_AUDIO_DEVICES "Build crush with JUCE_ALSA=0 / JUCE_JACK=0 (no Standalone audio I/O on Linux)" OFF)
# Offscreen PNG render of the editor, for visual checks against reference.png.
option(ODDLY_BUILD_SNAPSHOT "Build the CrushSnapshot dev tool" OFF)

# --- DSP core: no JUCE GUI, testable on its own --------------------------------
# Interface target: sources compile into each consumer, avoiding duplicate JUCE module symbols.
add_library(CrushDSP INTERFACE)
target_sources(CrushDSP INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source/CrushDSP.cpp)
target_include_directories(CrushDSP INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_link_libraries(CrushDSP INTERFACE juce::juce_audio_basics)

# --- Plugin -------------------------------------------------------------------
set(CRUSH_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CRUSH_FORMATS AU)
endif()

juce_add_plugin(Crush
    COMPANY_NAME "oddly"
    BUNDLE_ID com.oddly.crush
    PLUGIN_MANUFACTURER_CODE Oddl
    PLUGIN_CODE Crsh
    FORMATS ${CRUSH_FORMATS}
    PRODUCT_NAME "crush"
    VERSION 1.0.0
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

clap_juce_extensions_plugin(TARGET Crush
    CLAP_ID "com.oddly.crush"
    CLAP_FEATURES audio-effect distortion stereo mono)

set(CRUSH_UI_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/BlobVisualizer.cpp)

target_sources(Crush PRIVATE ${CRUSH_UI_SOURCES})

set(CRUSH_DEFINITIONS
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0)
if(ODDLY_DISABLE_AUDIO_DEVICES)
    list(APPEND CRUSH_DEFINITIONS JUCE_ALSA=0 JUCE_JACK=0)
endif()

target_compile_definitions(Crush PUBLIC ${CRUSH_DEFINITIONS})

target_link_libraries(Crush
    PRIVATE CrushDSP OddlyUI
            juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# --- Tests --------------------------------------------------------------------
if(STOLENFIRE_BUILD_TESTS)
    juce_add_console_app(CrushTests PRODUCT_NAME "CrushTests")
    target_sources(CrushTests PRIVATE Tests/CrushDSPTests.cpp)
    target_compile_definitions(CrushTests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(CrushTests PRIVATE CrushDSP Catch2::Catch2WithMain
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    include(CTest)
    add_test(NAME CrushTests COMMAND CrushTests)
endif()

# --- Dev tool: offscreen editor render ---------------------------------------
if(ODDLY_BUILD_SNAPSHOT)
    juce_add_console_app(CrushSnapshot PRODUCT_NAME "CrushSnapshot")
    target_sources(CrushSnapshot PRIVATE Tools/Snapshot.cpp ${CRUSH_UI_SOURCES})
    target_compile_definitions(CrushSnapshot PRIVATE ${CRUSH_DEFINITIONS} JucePlugin_Build_Standalone=0)
    target_link_libraries(CrushSnapshot PRIVATE CrushDSP OddlyUI juce::juce_audio_utils
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
