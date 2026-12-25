cmake_minimum_required(VERSION 3.22)

# Universal binary på macOS (Apple Silicon + Intel). Måste sättas före project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(mdl4 VERSION 1.1.0 LANGUAGES C CXX)

# Allt som maskinerna delar: utseende, hjälpsida, låtform, ackord, typsnitt och logga.
get_filename_component(IJOLI_SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared" ABSOLUTE)
include_directories(${IJOLI_SHARED})
include(${IJOLI_SHARED}/license/license.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Motortester utan JUCE (körs först, snabbt).
option(IJOLI_TESTS "Bygg motortesterna" ON)
if(IJOLI_TESTS)
    add_executable(EngineTest tests/EngineTest.cpp Source/engine/Engine.cpp Source/music/Theory.cpp)
endif()

option(MDL4_BUILD_PLUGIN "Bygg pluginet (kräver JUCE)" ON)
if(NOT MDL4_BUILD_PLUGIN)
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

set(MDL4_FORMATS VST3)
if(APPLE)
    list(APPEND MDL4_FORMATS AU)
endif()

juce_add_plugin(mdl4
    # Tillverkar- och pluginkoden (Ijol/Mdl4) och BUNDLE_ID får ALDRIG ändras – DAW:ar känner igen pluginet på dem.
    COMPANY_NAME "ijoli instruments"
    BUNDLE_ID "se.ijoli.instruments.mdl4"
    PLUGIN_MANUFACTURER_CODE Ijol
    PLUGIN_CODE Mdl4
    FORMATS ${MDL4_FORMATS}
    PRODUCT_NAME "mdl4"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(MDL4_SOURCES
    Source/engine/Engine.cpp
    Source/music/Theory.cpp
    Source/plugin/Parameters.cpp
    Source/plugin/PluginProcessor.cpp
    Source/plugin/MidiExport.cpp
    Source/plugin/Presets.cpp
    Source/plugin/Samples.cpp
    Source/ui/Assets.cpp
    Source/ui/LookAndFeel.cpp
    Source/ui/ChordPage.cpp
    Source/ui/PresetBar.cpp
    Source/ui/SampleSlot.cpp
    Source/ui/Editor.cpp)
target_sources(mdl4 PRIVATE ${MDL4_SOURCES})

juce_add_binary_data(mdl4Assets
    NAMESPACE Mdl4Assets
    HEADER_NAME BinaryData.h
    SOURCES
        ${IJOLI_SHARED}/fonts/DejaVuSansMono-Bold.ttf
        ${IJOLI_SHARED}/fonts/texgyreheroscn-bold.otf
        ${IJOLI_SHARED}/fonts/texgyreheroscn-regular.otf
        ${IJOLI_SHARED}/fonts/texgyreheros-bold.otf
        ${IJOLI_SHARED}/fonts/Michroma-Regular.ttf
        guide/guide.txt
        ${IJOLI_SHARED}/guide/together.txt
        guide/controls.txt
        ${IJOLI_SHARED}/assets/light/logo_mark.png)
set_target_properties(mdl4Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(mdl4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    MDL4_VERSION="${PROJECT_VERSION}")

target_link_libraries(mdl4
    PRIVATE
        mdl4Assets
        ijoli_license
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Skärmdump av det riktiga fönstret (granskas i CI-loggen).
option(IJOLI_TESTS "Bygg skärmdumpsprogrammet" ON)
if(IJOLI_TESTS)
    juce_add_console_app(Mdl4Shot PRODUCT_NAME "Mdl4Shot")
    target_sources(Mdl4Shot PRIVATE tests/Shot.cpp ${MDL4_SOURCES})
    target_compile_definitions(Mdl4Shot PRIVATE
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    MDL4_VERSION="${PROJECT_VERSION}")
    target_link_libraries(Mdl4Shot
        PRIVATE
            mdl4Assets
            ijoli_license
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
