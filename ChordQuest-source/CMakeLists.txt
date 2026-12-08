cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(ChordQuest VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CQ_BUILD_PLUGIN "Build the JUCE plugin (VST3 / AU / Standalone)" ON)
option(CQ_COPY_PLUGIN "Copy the plugin to the system plug-in folders after building" OFF)
set(CQ_JUCE_DIR "" CACHE PATH "Use a local JUCE checkout instead of downloading it")

# ---------------------------------------------------------------------------
# Framework-independent core: MIDI engine, music theory, pixel UI
add_library(cq_core STATIC
    Source/core/Params.cpp
    Source/core/Theory.cpp
    Source/core/Engine.cpp
    Source/ui/PixelCanvas.cpp
    Source/ui/QuestUI.cpp)
target_include_directories(cq_core PUBLIC Source)
set_target_properties(cq_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

enable_testing()
add_executable(ChordQuestTests tests/engine_tests.cpp)
target_link_libraries(ChordQuestTests PRIVATE cq_core)
add_test(NAME engine COMMAND ChordQuestTests)

add_executable(ChordQuestPreview tools/render_preview.cpp)
target_link_libraries(ChordQuestPreview PRIVATE cq_core)

# ---------------------------------------------------------------------------
if(CQ_BUILD_PLUGIN)
    if(CQ_JUCE_DIR)
        add_subdirectory(${CQ_JUCE_DIR} JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.9
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    juce_add_plugin(ChordQuest
        PRODUCT_NAME "Chord Quest"
        COMPANY_NAME "Astral"
        BUNDLE_ID com.astral.chordquest
        DESCRIPTION "RPG-flavoured MIDI chord and arpeggio generator"
        PLUGIN_MANUFACTURER_CODE Astl
        PLUGIN_CODE CdQt
        FORMATS VST3 AU Standalone
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES Instrument Generator
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        COPY_PLUGIN_AFTER_BUILD ${CQ_COPY_PLUGIN})

    target_sources(ChordQuest PRIVATE
        Source/plugin/PluginProcessor.cpp
        Source/plugin/PluginEditor.cpp)

    target_compile_definitions(ChordQuest PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(ChordQuest
        PRIVATE
            cq_core
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()
