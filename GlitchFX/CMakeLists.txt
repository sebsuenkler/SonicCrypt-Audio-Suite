cmake_minimum_required(VERSION 3.22)

project(GlitchFX VERSION 1.0.0 LANGUAGES C CXX)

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
    set(GLITCHFX_FORMATS VST3 AU Standalone)
else()
    set(GLITCHFX_FORMATS VST3 Standalone)
endif()

juce_add_plugin(GlitchFX
    COMPANY_NAME "SonicCrypt"
    BUNDLE_ID "com.SonicCrypt.GlitchFX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE SnCr
    PLUGIN_CODE ScGx
    FORMATS ${GLITCHFX_FORMATS}
    PRODUCT_NAME "GlitchFX"
)

target_sources(GlitchFX
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/GlitchSequencer.h
        Source/GlitchDSP.h
)

target_include_directories(GlitchFX
    PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../Shared"
)

target_compile_definitions(GlitchFX
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(GlitchFX PRIVATE /utf-8)
endif()

target_link_libraries(GlitchFX
    PRIVATE
        SCLogoData
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(GlitchFX)
