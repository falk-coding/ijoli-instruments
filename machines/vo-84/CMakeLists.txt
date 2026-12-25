cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(vo84 VERSION 1.1.0 LANGUAGES C CXX)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../shared/kit/kit.cmake)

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
add_library(flite_voice STATIC ${FLITE_SRC} Source/speech.c)
target_include_directories(flite_voice PRIVATE ${FLITE_DIR}/include ${FLITE_DIR}/lang/usenglish ${FLITE_DIR}/lang/cmulex)
target_compile_definitions(flite_voice PRIVATE CST_NO_SOCKETS CST_AUDIO_NONE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
set_target_properties(flite_voice PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
if(MSVC)
    target_compile_options(flite_voice PRIVATE /w)
else()
    target_compile_options(flite_voice PRIVATE -w)
endif()

ijoli_machine(vo84 "VO-84" Vo84 TRUE flite_voice)
