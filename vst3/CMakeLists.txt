cmake_minimum_required (VERSION 3.22)
project (NegativeHarmony VERSION 1.1.0)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
if (MSVC)
    # One self-contained .vst3 that doesn't need the Visual C++ runtime installed.
    set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif ()

# JUCE: use a local copy with -DNH_JUCE_DIR=..., otherwise download it.
set (NH_JUCE_DIR "" CACHE PATH "Path to a JUCE checkout (optional)")
if (NH_JUCE_DIR)
    add_subdirectory (${NH_JUCE_DIR} juce)
else ()
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (JUCE)
endif ()

juce_add_plugin (NegativeHarmony
    COMPANY_NAME "nmkeraj"
    PLUGIN_MANUFACTURER_CODE Nmkj
    PLUGIN_CODE NgHd
    PRODUCT_NAME "Negative Harmony Device"
    FORMATS VST3
    IS_SYNTH TRUE                 # loads as an instrument, so hosts give it MIDI in and out
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Tools)

set (NH_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources (NegativeHarmony PRIVATE ${NH_SOURCES})
target_compile_definitions (NegativeHarmony PUBLIC
    NH_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries (NegativeHarmony
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Tests
option (NH_BUILD_TESTS "Build the tests" ON)
if (NH_BUILD_TESTS)
    enable_testing ()

    add_executable (nh_logic_test tests/logic_test.cpp)
    add_test (NAME logic COMMAND nh_logic_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle.txt)

    juce_add_console_app (nh_plugin_test PRODUCT_NAME "nh_plugin_test")
    target_sources (nh_plugin_test PRIVATE tests/plugin_test.cpp ${NH_SOURCES})
    target_compile_definitions (nh_plugin_test PRIVATE NH_VERSION="${PROJECT_VERSION}" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries (nh_plugin_test PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
    add_test (NAME plugin COMMAND nh_plugin_test)
endif ()
