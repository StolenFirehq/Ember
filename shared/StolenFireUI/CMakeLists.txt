# Shared Stolen Fire UI: LookAndFeel, fonts, colours, visualizer base, preset browser.
# INTERFACE so sources compile inside each plugin (no duplicate JUCE module symbols).
add_library(StolenFireUI INTERFACE)
target_include_directories(StolenFireUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
# UI agent: add target_sources(StolenFireUI INTERFACE ...) and juce_add_binary_data for fonts here.
