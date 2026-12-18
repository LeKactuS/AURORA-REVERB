cmake_minimum_required(VERSION 3.22)

project(AURORA_REVERB VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static runtime: the plugin DLL does not depend on the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(AURORA_BUILD_PLUGIN "Build the JUCE plugin (VST3 + Standalone)" ON)
option(AURORA_BUILD_TESTS  "Build the offline DSP tests" ON)

# -----------------------------------------------------------------------------
# DSP core: plain C++, no JUCE. Shared by the plugin and the tests.
# -----------------------------------------------------------------------------
add_library(aurora_dsp STATIC
    Source/DSP/ReverbEngine.cpp
    Source/DSP/Algorithms/AlgorithmRegistry.cpp
    Source/DSP/Algorithms/FdnHall.cpp
    Source/DSP/Algorithms/FreeverbRoom.cpp
    Source/DSP/Algorithms/DattorroPlate.cpp)
target_include_directories(aurora_dsp PUBLIC Source)
set_target_properties(aurora_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(aurora_dsp PRIVATE /W4 /fp:fast)
else()
    target_compile_options(aurora_dsp PRIVATE -Wall -Wextra -ffast-math)
endif()

if(AURORA_BUILD_TESTS)
    add_executable(AuroraDspTests tests/DspTests.cpp)
    target_link_libraries(AuroraDspTests PRIVATE aurora_dsp)

    # Offline renderer: demo / WAV file through every factory preset -> WAV files
    add_executable(AuroraRender tools/RenderPresets.cpp)
    target_link_libraries(AuroraRender PRIVATE aurora_dsp)
endif()

# -----------------------------------------------------------------------------
# Plugin
# -----------------------------------------------------------------------------
if(AURORA_BUILD_PLUGIN)
    add_subdirectory(libs/JUCE)

    juce_add_plugin(AuroraReverb
        COMPANY_NAME            "Aurora Audio"
        PLUGIN_MANUFACTURER_CODE Aurx
        PLUGIN_CODE             Aurv
        FORMATS                 VST3 Standalone
        PRODUCT_NAME            "Aurora Reverb"
        IS_SYNTH                FALSE
        NEEDS_MIDI_INPUT        FALSE
        NEEDS_MIDI_OUTPUT       FALSE
        IS_MIDI_EFFECT          FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES         Fx Reverb)

    target_sources(AuroraReverb PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Params/Parameters.cpp
        Source/Presets/PresetManager.cpp
        Source/UI/AuroraLookAndFeel.cpp
        Source/UI/NeonKnob.cpp
        Source/UI/AuraVisualizer.cpp
        Source/UI/Background.cpp)

    target_compile_definitions(AuroraReverb PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(AuroraReverb
        PRIVATE
            aurora_dsp
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    # Copy the finished .vst3 to <repo>/dist so FL Studio can scan a fixed folder.
    if(WIN32)
    # The DLL lives in "<bundle>.vst3/Contents/x86_64-win/": the bundle is two levels up.
    add_custom_command(TARGET AuroraReverb_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist/VST3"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "$<TARGET_FILE_DIR:AuroraReverb_VST3>/../.."
                "${CMAKE_SOURCE_DIR}/dist/VST3/Aurora Reverb.vst3"
        COMMENT "Copying Aurora Reverb.vst3 to dist/VST3")
    endif()
endif()
