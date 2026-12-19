cmake_minimum_required(VERSION 3.22)

# Universal binary på macOS (Apple Silicon + Intel). Måste sättas före project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(blatim VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Motortester utan JUCE (körs först, snabbt).
option(BLATIM_BUILD_TESTS "Bygg motortesterna" ON)
if(BLATIM_BUILD_TESTS)
    add_executable(EngineTest tests/EngineTest.cpp Source/engine/Engine.cpp Source/music/Theory.cpp)
endif()

option(BLATIM_BUILD_PLUGIN "Bygg pluginet (kräver JUCE)" ON)
if(NOT BLATIM_BUILD_PLUGIN)
    return()
endif()

# JUCE: lokal kopia om JUCE_DIR är satt, annars hämta från GitHub.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.10
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(BLATIM_FORMATS VST3)
if(APPLE)
    list(APPEND BLATIM_FORMATS AU)
endif()

juce_add_plugin(blatim
    # Tillverkar- och pluginkoden (Falk/Blat) och BUNDLE_ID får ALDRIG ändras – DAW:ar känner igen pluginet på dem.
    COMPANY_NAME "falk elektro"
    BUNDLE_ID "com.falkelektro.blatim"
    PLUGIN_MANUFACTURER_CODE Falk
    PLUGIN_CODE Blat
    FORMATS ${BLATIM_FORMATS}
    PRODUCT_NAME "blatim"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(blatim PRIVATE
    Source/engine/Engine.cpp
    Source/music/Theory.cpp
    Source/plugin/Parameters.cpp
    Source/plugin/PluginProcessor.cpp
    Source/plugin/MidiExport.cpp
    Source/plugin/Presets.cpp
    Source/ui/Assets.cpp
    Source/ui/LookAndFeel.cpp
    Source/ui/ChordPage.cpp
    Source/ui/Editor.cpp)

# Bilder i assets/ och typsnitt byggs in automatiskt. Lägg till/byt PNG:er utan att röra den här filen
# (kör cmake igen efter att du lagt till en ny fil).
file(GLOB BLATIM_PNGS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*.png")
juce_add_binary_data(blatimAssets
    NAMESPACE BlatimAssets
    HEADER_NAME BinaryData.h
    SOURCES
        fonts/DejaVuSansMono-Bold.ttf
        fonts/texgyreheroscn-bold.otf
        fonts/texgyreheroscn-regular.otf
        fonts/texgyreheros-bold.otf
        fonts/texgyreadventor-bold.otf
        ${BLATIM_PNGS})
set_target_properties(blatimAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(blatim PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    BLATIM_VERSION="${PROJECT_VERSION}")

target_link_libraries(blatim
    PRIVATE
        blatimAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
