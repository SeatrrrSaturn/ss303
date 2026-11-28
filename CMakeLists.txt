cmake_minimum_required(VERSION 3.22)

project(ss303 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --------------------------------------------------------------------------------
# JUCE (use the local checkout shared with the other plugins in this tree)
# --------------------------------------------------------------------------------
set(JUCE_LOCAL "${CMAKE_CURRENT_SOURCE_DIR}/../_deps/juce" CACHE PATH "Local JUCE checkout")
if(NOT EXISTS "${JUCE_LOCAL}/CMakeLists.txt")
    set(JUCE_LOCAL "D:/work/_deps/juce")
endif()
message(STATUS "Using JUCE at ${JUCE_LOCAL}")
add_subdirectory("${JUCE_LOCAL}" JUCE)

# --------------------------------------------------------------------------------
# Plugin target: VST3 + Standalone ("exe")
# --------------------------------------------------------------------------------
juce_add_plugin(ss303
    COMPANY_NAME              "Seater Saturn"
    COMPANY_WEBSITE           "https://github.com/"
    BUNDLE_ID                 "com.seatersaturn.ss303"
    PLUGIN_MANUFACTURER_CODE  "StSa"
    PLUGIN_CODE               "Ss03"
    PRODUCT_NAME              "ss303"
    PLUGIN_NAME               "ss303"
    FORMATS                   VST3 Standalone
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_CATEGORIES           "Instrument Synth"
    DESCRIPTION               "ss303 - 303 style bass synthesizer"
)

target_sources(ss303 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Ss303LookAndFeel.cpp
    Source/Ss303Components.cpp
    Source/Circuit303.cpp
)

target_compile_definitions(ss303 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_WINRT_MIDI=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(ss303 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
PUBLIC
    juce::juce_recommended_config_flags
)

