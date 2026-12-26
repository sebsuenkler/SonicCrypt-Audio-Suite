cmake_minimum_required(VERSION 3.22)

project(KickForge VERSION 1.2.0 LANGUAGES C CXX)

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

if(APPLE)
    set(KICKFORGE_FORMATS VST3 AU Standalone)
else()
    set(KICKFORGE_FORMATS VST3 Standalone)
endif()

juce_add_plugin(KickForge
    COMPANY_NAME "SonicCrypt"
    COMPANY_WEBSITE "https://soniccrypt.org/"
    BUNDLE_ID "com.SonicCrypt.KickForge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE SnCr
    PLUGIN_CODE ScKf
    FORMATS ${KICKFORGE_FORMATS}
    PRODUCT_NAME "KickForge"
)

target_sources(KickForge
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/KickForgeDSP.h
        Source/KickForgePresets.h
)

target_include_directories(KickForge
    PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../Shared"
)

target_compile_definitions(KickForge
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(KickForge PRIVATE /utf-8)
endif()

target_link_libraries(KickForge
    PRIVATE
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

juce_generate_juce_header(KickForge)

# Automated DSP + Cross-Plugin Shared-Memory Link Verification Harness
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/Tests/KickForgeDspTest.cpp")
    add_executable(KickForgeDspTest Tests/KickForgeDspTest.cpp)
    target_include_directories(KickForgeDspTest
        PRIVATE
            Source
            "${CMAKE_CURRENT_LIST_DIR}/../Shared"
    )
    target_link_libraries(KickForgeDspTest
        PRIVATE
            juce::juce_core
            juce::juce_audio_basics
            juce::juce_dsp
    )
    target_compile_definitions(KickForgeDspTest PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0)
    if(MSVC)
        target_compile_options(KickForgeDspTest PRIVATE /utf-8)
    endif()
endif()
