# --- DSP core: no JUCE GUI, testable on its own --------------------------------
# Interface target: sources compile into each consumer, avoiding duplicate JUCE module symbols.
add_library(EmberDSP INTERFACE)
target_sources(EmberDSP INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source/EmberSaturator.cpp)
target_include_directories(EmberDSP INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_link_libraries(EmberDSP INTERFACE juce::juce_dsp)

# --- Plugin -------------------------------------------------------------------
set(EMBER_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND EMBER_FORMATS AU)
endif()

juce_add_plugin(Ember
    COMPANY_NAME "Stolen Fire"
    COMPANY_WEBSITE "https://github.com/StolenFirehq"
    BUNDLE_ID com.stolenfire.ember
    PLUGIN_MANUFACTURER_CODE Stfr
    PLUGIN_CODE Embr
    FORMATS ${EMBER_FORMATS}
    PRODUCT_NAME "Ember"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

clap_juce_extensions_plugin(TARGET Ember
    CLAP_ID "com.stolenfire.ember"
    CLAP_FEATURES audio-effect distortion stereo mono)

juce_add_binary_data(EmberPresets
    HEADER_NAME EmberPresets.h
    NAMESPACE EmberPresets
    SOURCES
        Presets/Candlelight.xml
        Presets/WarmBus.xml
        Presets/BassCoal.xml
        Presets/VocalEmber.xml
        Presets/DrumBurn.xml
        Presets/GuitarBlaze.xml
        Presets/Wildfire.xml)
set_target_properties(EmberPresets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Ember PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/EmberVisualizer.cpp)

target_compile_definitions(Ember PUBLIC
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Ember
    PRIVATE EmberDSP EmberPresets StolenFireUI
            juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# --- Tests --------------------------------------------------------------------
if(STOLENFIRE_BUILD_TESTS)
    juce_add_console_app(EmberTests PRODUCT_NAME "EmberTests")
    target_sources(EmberTests PRIVATE Tests/EmberSaturatorTests.cpp)
    target_compile_definitions(EmberTests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(EmberTests PRIVATE EmberDSP Catch2::Catch2WithMain
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    include(CTest)
    add_test(NAME EmberTests COMMAND EmberTests)
endif()
