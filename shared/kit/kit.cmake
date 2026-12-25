# Maskiner som bygger på shared/kit (KL-27, VO-84, FX-1). Anropas efter project() i maskinens CMakeLists.txt.
get_filename_component(IJOLI_SHARED "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
include_directories(${IJOLI_SHARED})
include(${IJOLI_SHARED}/license/license.cmake)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(IJOLI_TESTS "Bygg testprogrammen" ON)

include(FetchContent)
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/juce)
else()
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(KIT_FORMATS VST3)
if(APPLE)
    list(APPEND KIT_FORMATS AU)
endif()

# Pluginkoderna och BUNDLE_ID får ALDRIG ändras efter release – DAW:ar känner igen pluginen på dem.
# ijoli_machine(<target> "<namn>" <pluginkod> <TRUE = synt, FALSE = effekt> [extra bibliotek ...])
function(ijoli_machine TARGET NAME CODE SYNTH)
    set(logo light)
    if("${TARGET}" STREQUAL "vo84")   # röd panel: röda punkter skulle försvinna
        set(logo plain)
    endif()
    if(SYNTH)
        set(kind IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice)
    else()
        set(kind IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE VST3_CATEGORIES Fx AU_MAIN_TYPE kAudioUnitType_Effect)
    endif()
    juce_add_plugin(${TARGET} COMPANY_NAME "ijoli instruments" BUNDLE_ID "se.ijoli.instruments.${TARGET}" PLUGIN_MANUFACTURER_CODE Ijol PLUGIN_CODE ${CODE}
        FORMATS ${KIT_FORMATS} PRODUCT_NAME "${NAME}" ${kind} NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        MICROPHONE_PERMISSION_ENABLED FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
    juce_add_binary_data(${TARGET}Assets NAMESPACE LabAssets HEADER_NAME BinaryData.h SOURCES
        ${IJOLI_SHARED}/fonts/DejaVuSansMono-Bold.ttf ${IJOLI_SHARED}/fonts/texgyreheroscn-bold.otf ${IJOLI_SHARED}/fonts/texgyreheroscn-regular.otf ${IJOLI_SHARED}/fonts/texgyreheros-bold.otf ${IJOLI_SHARED}/fonts/Michroma-Regular.ttf
        ${IJOLI_SHARED}/assets/${logo}/logo_mark.png ${IJOLI_SHARED}/guide/together.txt guide/guide.txt guide/controls.txt)
    set_target_properties(${TARGET}Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)
    set(defs JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 LAB_VERSION="${PROJECT_VERSION}")
    set(src ${IJOLI_SHARED}/kit/Machine.cpp ${IJOLI_SHARED}/kit/Panel.cpp Source/Product.cpp)
    set(libs ${TARGET}Assets ijoli_license juce::juce_audio_utils ${ARGN})
    target_sources(${TARGET} PRIVATE ${src})
    target_compile_definitions(${TARGET} PUBLIC ${defs})
    target_link_libraries(${TARGET} PRIVATE ${libs} PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
    if(IJOLI_TESTS)
        juce_add_console_app(${TARGET}Shot PRODUCT_NAME "${TARGET}Shot")
        target_sources(${TARGET}Shot PRIVATE ${src} ${IJOLI_SHARED}/kit/tests/Shot.cpp)
        target_compile_definitions(${TARGET}Shot PRIVATE ${defs} JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(${TARGET}Shot PRIVATE ${libs} juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    endif()
endfunction()
