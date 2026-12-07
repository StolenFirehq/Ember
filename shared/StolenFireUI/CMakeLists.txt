# Shared Stolen Fire UI: LookAndFeel, fonts, colours, visualizer base, preset browser.
# INTERFACE so sources compile inside each plugin (no duplicate JUCE module symbols).
add_library(StolenFireUI INTERFACE)
target_include_directories(StolenFireUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_sources(StolenFireUI INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/StolenFireLookAndFeel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Widgets.cpp)

# Brand fonts (SIL OFL 1.1, licences next to the files). Only the weights the UI uses.
juce_add_binary_data(StolenFireFonts
    HEADER_NAME StolenFireFonts.h
    NAMESPACE StolenFireFonts
    SOURCES
        Fonts/SpaceGrotesk-Medium.ttf
        Fonts/Inter-Medium.ttf
        Fonts/JetBrainsMono-Medium.ttf)
set_target_properties(StolenFireFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(StolenFireUI INTERFACE StolenFireFonts)
