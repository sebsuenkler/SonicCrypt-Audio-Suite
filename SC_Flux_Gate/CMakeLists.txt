cmake_minimum_required(VERSION 3.22)

project(SC_Flux_Gate VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT TARGET juce::juce_core)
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
endif()

if(NOT TARGET SCLogoData)
    juce_add_binary_data(SCLogoData SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Assets/logo.png")
    set_target_properties(SCLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

if(APPLE)
    set(SCFG_FORMATS VST3 AU Standalone)
else()
    set(SCFG_FORMATS VST3 Standalone)
endif()

juce_add_plugin(SC_Flux_Gate
    COMPANY_NAME "SonicCrypt"
    COMPANY_WEBSITE "https://soniccrypt.org/"
    BUNDLE_ID "com.SonicCrypt.SCFluxGate"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE # it processes audio: as a MIDI effect the AU gets no sound in Logic
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Sncr
    PLUGIN_CODE Scfg
    FORMATS ${SCFG_FORMATS}
    PRODUCT_NAME "SC Flux Gate"
)

target_sources(SC_Flux_Gate
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/FluxEngine.h
)

target_include_directories(SC_Flux_Gate
    PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../Shared"
)

target_compile_definitions(SC_Flux_Gate
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(SC_Flux_Gate PRIVATE /utf-8)
endif()

target_link_libraries(SC_Flux_Gate
    PRIVATE
        SCLogoData
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(SC_Flux_Gate)
