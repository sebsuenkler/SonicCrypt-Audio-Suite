cmake_minimum_required(VERSION 3.22)

project(SonicCryptAudioSuite VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Shared JUCE 9.0.5 discovery for all SonicCrypt plugins
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
elseif(EXISTS "C:/AI/JUCE/CMakeLists.txt")
    add_subdirectory("C:/AI/JUCE" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Shared embedded SonicCrypt logo for legacy SC_* plugins
juce_add_binary_data(SCLogoData
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/Assets/logo.png"
)
set_target_properties(SCLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(SONICCRYPT_BUILD_HELLGATE          "Build Hellgate Synthesizer" ON)
option(SONICCRYPT_BUILD_HELLGATEVOX       "Build HellgateVox Vocal FX & Vocoder" ON)
option(SONICCRYPT_BUILD_GLITCHFX          "Build GlitchFX 12-Lane Sequenced Multi-FX" ON)
option(SONICCRYPT_BUILD_NOCTILITH         "Build Noctilith Dark Ambient Synthesizer" ON)
option(SONICCRYPT_BUILD_SC_CHAOS_ENGINE   "Build SC Chaos Engine Industrial Noise Synth" ON)
option(SONICCRYPT_BUILD_SC_FLUX_GATE      "Build SC Flux Gate Euclidean Sequencer" ON)
option(SONICCRYPT_BUILD_SC_SEQ            "Build SC Seq Poly-Rhythmic Sequencer" ON)
option(SONICCRYPT_BUILD_OVERPRESSURE      "Build Overpressure 4-Band Parallel Multiband Distortion" ON)
option(SONICCRYPT_BUILD_KICKFORGE         "Build KickForge Modular Kick Synthesizer" ON)
option(SONICCRYPT_BUILD_KICKFORGE_DUCKER  "Build KickForge Ducker Frequency-Tracking Bass Ducker" ON)

if(SONICCRYPT_BUILD_HELLGATE)
    add_subdirectory(Hellgate)
endif()

if(SONICCRYPT_BUILD_HELLGATEVOX)
    add_subdirectory(HellgateVox)
endif()

if(SONICCRYPT_BUILD_GLITCHFX)
    add_subdirectory(GlitchFX)
endif()

if(SONICCRYPT_BUILD_NOCTILITH)
    add_subdirectory(Noctilith)
endif()

if(SONICCRYPT_BUILD_SC_CHAOS_ENGINE)
    add_subdirectory(SC_Chaos_Engine)
endif()

if(SONICCRYPT_BUILD_SC_FLUX_GATE)
    add_subdirectory(SC_Flux_Gate)
endif()

if(SONICCRYPT_BUILD_SC_SEQ)
    add_subdirectory(SC_Seq)
endif()

if(SONICCRYPT_BUILD_OVERPRESSURE)
    add_subdirectory(Overpressure)
endif()

if(SONICCRYPT_BUILD_KICKFORGE)
    add_subdirectory(KickForge)
endif()

if(SONICCRYPT_BUILD_KICKFORGE_DUCKER)
    add_subdirectory(KickForgeDucker)
endif()
