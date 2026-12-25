cmake_minimum_required(VERSION 3.22)

# Universal binary på macOS (Apple Silicon + Intel). Måste sättas före project().
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(AD6 VERSION 1.0.0 LANGUAGES C CXX)

# Allt som maskinerna delar: utseende, hjälpsida, låtform, ackord, typsnitt och logga.
get_filename_component(FALK_SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared" ABSOLUTE)
include_directories(${FALK_SHARED})
include(${FALK_SHARED}/license/license.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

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

set(AD6_FORMATS VST3)
if(APPLE)
    list(APPEND AD6_FORMATS AU)
endif()

juce_add_plugin(AD6
    # Falk Instruments AD-6. Tillverkar- och pluginkoden (Falk/Ad6k) och BUNDLE_ID får ALDRIG ändras
    # efter release – DAW:ar känner igen pluginet på dem.
    COMPANY_NAME "Falk Instruments"
    BUNDLE_ID "com.falkinstruments.ad6"
    PLUGIN_MANUFACTURER_CODE Falk
    PLUGIN_CODE Ad6k
    FORMATS ${AD6_FORMATS}
    PRODUCT_NAME "AD-6"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(AD6_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/Pattern.cpp
    Source/Kits.cpp
    Source/Skin.cpp
    Source/SampleLayer.cpp)

target_sources(AD6 PRIVATE ${AD6_SOURCES})

# Inbäddade typsnitt (TeX Gyre Heros/GUST, Michroma/OFL, DejaVu – licenser i fonts/) och Falk-monogrammet.
juce_add_binary_data(Ad6Assets
    NAMESPACE Ad6Assets
    SOURCES
        ${FALK_SHARED}/fonts/texgyreheroscn-bold.otf
        ${FALK_SHARED}/fonts/texgyreheroscn-regular.otf
        ${FALK_SHARED}/fonts/texgyreheros-bold.otf
        ${FALK_SHARED}/fonts/Michroma-Regular.ttf
        ${FALK_SHARED}/fonts/DejaVuSansMono-Bold.ttf
        ${FALK_SHARED}/assets/dark/logo_mark.png
        guide/guide.txt
        ${FALK_SHARED}/guide/together.txt
        guide/controls.txt)
set_target_properties(Ad6Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(AD6_DEFINES
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    AD6_VERSION="${PROJECT_VERSION}")

target_compile_definitions(AD6 PUBLIC ${AD6_DEFINES})
target_link_libraries(AD6
    PRIVATE
        Ad6Assets
        falk_license
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(FALK_TESTS "Bygg testprogrammet" ON)
if(FALK_TESTS)
    juce_add_console_app(Ad6Tests PRODUCT_NAME "Ad6Tests")
    target_sources(Ad6Tests PRIVATE tests/Ad6Tests.cpp ${AD6_SOURCES})
    target_compile_definitions(Ad6Tests PRIVATE ${AD6_DEFINES})
    target_link_libraries(Ad6Tests
        PRIVATE
            Ad6Assets
            falk_license
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
