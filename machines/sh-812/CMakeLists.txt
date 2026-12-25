cmake_minimum_required(VERSION 3.22)

# Universal binary på macOS (Apple Silicon + Intel). Måste sättas före project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(SH812 VERSION 1.1.0 LANGUAGES C CXX)

# Allt som maskinerna delar: utseende, hjälpsida, låtform, ackord, typsnitt och logga.
get_filename_component(IJOLI_SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared" ABSOLUTE)
include_directories(${IJOLI_SHARED})
include(${IJOLI_SHARED}/license/license.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: statisk C++-runtime så att pluginet fungerar utan Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE: använd lokal kopia om JUCE_DIR är satt, annars hämta från GitHub.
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

set(SH812_FORMATS VST3)
if(APPLE)
    list(APPEND SH812_FORMATS AU)
endif()

juce_add_plugin(SH812
    # ijoli instruments SH-812. Tillverkar- och pluginkoden (Ijol/S812) och BUNDLE_ID får ALDRIG ändras
    # efter release – DAW:ar känner igen pluginet på dem.
    COMPANY_NAME "ijoli instruments"
    BUNDLE_ID "se.ijoli.instruments.sh812"
    PLUGIN_MANUFACTURER_CODE Ijol
    PLUGIN_CODE S812
    FORMATS ${SH812_FORMATS}
    PRODUCT_NAME "SH-812"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(SH812_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/Presets.cpp
    Source/dsp/SynthEngine.cpp
    Source/dsp/Effects.cpp
    Source/seq/Sequencer.cpp
    Source/SeqPanel.cpp
    Source/PolyPanel.cpp)

target_sources(SH812 PRIVATE ${SH812_SOURCES})

# Inbäddade typsnitt (TeX Gyre Heros/GUST, Michroma/OFL, DejaVu – licenser i fonts/) och FI-loggan.
juce_add_binary_data(Sh812Assets
    NAMESPACE Sh812Assets
    SOURCES
        ${IJOLI_SHARED}/fonts/texgyreheroscn-bold.otf
        ${IJOLI_SHARED}/fonts/texgyreheroscn-regular.otf
        ${IJOLI_SHARED}/fonts/texgyreheros-bold.otf
        ${IJOLI_SHARED}/fonts/Michroma-Regular.ttf
        ${IJOLI_SHARED}/fonts/DejaVuSansMono-Bold.ttf
        ${IJOLI_SHARED}/assets/light/logo_mark.png
        guide/guide.txt
        ${IJOLI_SHARED}/guide/together.txt
        guide/controls.txt)
set_target_properties(Sh812Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(SH812_DEFINES
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    SH812_VERSION="${PROJECT_VERSION}")

target_compile_definitions(SH812 PUBLIC ${SH812_DEFINES})

target_link_libraries(SH812
    PRIVATE
        Sh812Assets
        ijoli_license
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Tester: renderar alla presets, kollar NaN/klipp/CPU/röster, sparar WAV + skärmdump.
option(IJOLI_TESTS "Bygg testprogrammet" ON)
if(IJOLI_TESTS)
    juce_add_console_app(Sh812Tests PRODUCT_NAME "Sh812Tests")
    target_sources(Sh812Tests PRIVATE tests/RenderTest.cpp ${SH812_SOURCES})
    target_compile_definitions(Sh812Tests PRIVATE ${SH812_DEFINES} SH812_TESTS=1)
    target_link_libraries(Sh812Tests
        PRIVATE
            Sh812Assets
            ijoli_license
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
