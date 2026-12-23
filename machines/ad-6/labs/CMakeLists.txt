cmake_minimum_required(VERSION 3.22)

# Falk Instruments – nya maskiner: KL-27, VO-84 och FX-1. Delar utseende, hjälpsida och låtform med AD-6 (../Source).
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(falk_labs VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(LABS_BUILD_SHOT "Bygg test- och skärmdumpsprogrammen" ON)

include(FetchContent)
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/juce)
else()
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# Talsyntesen i VO-84: Flite 2.2 (Carnegie Mellon University, fri även i kommersiella produkter). Licensen: licenses/LICENSE-Flite.txt
if(NOT DEFINED FLITE_DIR)
    FetchContent_Declare(flite GIT_REPOSITORY https://github.com/festvox/flite.git GIT_TAG e9e2e37c329dbe98bfeb27a1828ef9a71fa84f88)
    FetchContent_GetProperties(flite)
    if(NOT flite_POPULATED)
        FetchContent_Populate(flite)
    endif()
    set(FLITE_DIR ${flite_SOURCE_DIR})
endif()
file(GLOB FLITE_SRC ${FLITE_DIR}/src/cg/*.c ${FLITE_DIR}/src/hrg/*.c ${FLITE_DIR}/src/lexicon/*.c ${FLITE_DIR}/src/regex/*.c ${FLITE_DIR}/src/speech/*.c
    ${FLITE_DIR}/src/stats/*.c ${FLITE_DIR}/src/synth/*.c ${FLITE_DIR}/src/utils/*.c ${FLITE_DIR}/src/wavesynth/*.c ${FLITE_DIR}/lang/usenglish/*.c
    ${FLITE_DIR}/lang/cmu_us_rms/*.c ${FLITE_DIR}/lang/cmu_us_slt/*.c ${FLITE_DIR}/lang/cmu_us_awb/*.c ${FLITE_DIR}/lang/cmu_us_kal/*.c)
# Inget nätverk, ingen ljudutgång, inga filer: bara text in och ljud ut.
list(FILTER FLITE_SRC EXCLUDE REGEX "(cst_socket|cst_url|cst_mmap_|cst_file_palmos|cst_file_wince|cst_cg_dump_voice|cst_cg_load_voice|synth/flite|cst_ssml)[^/]*\\.c$")
foreach(f cmu_lex.c cmu_lts_model.c cmu_lts_rules.c cmu_postlex.c cmu_lex_data.c cmu_lex_entries.c)
    list(APPEND FLITE_SRC ${FLITE_DIR}/lang/cmulex/${f})
endforeach()
add_library(flite_voice STATIC ${FLITE_SRC} products/vo84/speech.c)
target_include_directories(flite_voice PRIVATE ${FLITE_DIR}/include ${FLITE_DIR}/lang/usenglish ${FLITE_DIR}/lang/cmulex)
target_compile_definitions(flite_voice PRIVATE CST_NO_SOCKETS CST_AUDIO_NONE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
set_target_properties(flite_voice PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
if(MSVC)
    target_compile_options(flite_voice PRIVATE /w)
else()
    target_compile_options(flite_voice PRIVATE -w)
endif()

set(LABS_FORMATS VST3)
if(APPLE)
    list(APPEND LABS_FORMATS AU)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Pluginkoderna och BUNDLE_ID får ALDRIG ändras efter release – DAW:ar känner igen pluginen på dem.
function(falk_machine TARGET FOLDER NAME CODE SYNTH)
    if(SYNTH)
        set(kind IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice)
    else()
        set(kind IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE VST3_CATEGORIES Fx AU_MAIN_TYPE kAudioUnitType_Effect)
    endif()
    juce_add_plugin(${TARGET} COMPANY_NAME "Falk Instruments" BUNDLE_ID "com.falkinstruments.${TARGET}" PLUGIN_MANUFACTURER_CODE Falk PLUGIN_CODE ${CODE}
        FORMATS ${LABS_FORMATS} PRODUCT_NAME "${NAME}" ${kind} NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        MICROPHONE_PERMISSION_ENABLED FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
    juce_add_binary_data(${TARGET}Assets NAMESPACE LabAssets HEADER_NAME BinaryData.h SOURCES
        ${R}/fonts/DejaVuSansMono-Bold.ttf ${R}/fonts/texgyreheroscn-bold.otf ${R}/fonts/texgyreheroscn-regular.otf ${R}/fonts/texgyreheros-bold.otf ${R}/fonts/Michroma-Regular.ttf
        ${R}/assets/logo_mark.png ${R}/guide/together.txt products/${FOLDER}/guide/guide.txt products/${FOLDER}/guide/controls.txt)
    set_target_properties(${TARGET}Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)
    set(defs JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 LAB_VERSION="${PROJECT_VERSION}")
    set(src common/Machine.cpp common/Panel.cpp products/${FOLDER}/Product.cpp)
    set(libs ${TARGET}Assets juce::juce_audio_utils)
    if(FOLDER STREQUAL vo84)
        list(APPEND libs flite_voice)
    endif()
    target_sources(${TARGET} PRIVATE ${src})
    target_compile_definitions(${TARGET} PUBLIC ${defs})
    target_link_libraries(${TARGET} PRIVATE ${libs} PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
    if(LABS_BUILD_SHOT)
        juce_add_console_app(${TARGET}Shot PRODUCT_NAME "${TARGET}Shot")
        target_sources(${TARGET}Shot PRIVATE ${src} tests/Shot.cpp)
        target_compile_definitions(${TARGET}Shot PRIVATE ${defs} JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(${TARGET}Shot PRIVATE ${libs} juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    endif()
endfunction()

falk_machine(kl27 kl27 "KL-27" Kl27 TRUE)
falk_machine(vo84 vo84 "VO-84" Vo84 TRUE)
falk_machine(fx1  fx1  "FX-1"  Fx01 FALSE)
