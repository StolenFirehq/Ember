# Shared oddly UI: cream/ink LookAndFeel, fonts, procedural grain, header icon buttons.
# INTERFACE so sources compile inside each plugin (no duplicate JUCE module symbols).
add_library(OddlyUI INTERFACE)
target_include_directories(OddlyUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_sources(OddlyUI INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/OddlyLookAndFeel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Grain.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/HeaderIcons.cpp)

# Fonts (SIL OFL 1.1, licences next to the files).
# DM Sans Bold/Medium are static instances of the variable DM Sans from google/fonts.
# JetBrains Mono is shared with StolenFireUI (referenced by path, not copied).
juce_add_binary_data(OddlyFonts
    HEADER_NAME OddlyFonts.h
    NAMESPACE OddlyFonts
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Fonts/DMSans-Bold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/Fonts/DMSans-Medium.ttf
        ${CMAKE_SOURCE_DIR}/shared/StolenFireUI/Fonts/JetBrainsMono-Medium.ttf)
set_target_properties(OddlyFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(OddlyUI INTERFACE OddlyFonts)
