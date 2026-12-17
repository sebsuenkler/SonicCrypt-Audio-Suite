cmake_minimum_required(VERSION 3.22)

project(SonicCryptAudioSuite VERSION 1.0.0 LANGUAGES C CXX)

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

option(SONICCRYPT_BUILD_HELLGATE    "Build Hellgate Synthesizer" ON)
option(SONICCRYPT_BUILD_HELLGATEVOX "Build HellgateVox Vocal FX & Vocoder" ON)
option(SONICCRYPT_BUILD_GLITCHFX    "Build GlitchFX 12-Lane Sequenced Multi-FX" ON)
option(SONICCRYPT_BUILD_NOCTILITH   "Build Noctilith Dark Ambient Synthesizer" ON)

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
