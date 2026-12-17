cmake_minimum_required(VERSION 3.22)
project(TyrosArrangerVST VERSION 0.9.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE 8 no longer ships the legacy VST2 SDK headers. VST2 hosting can be
# enabled only when the developer supplies a compatible SDK directory.
set(VST2_SDK_DIR "" CACHE PATH "Path to a licensed/authorized legacy VST2 SDK root")
option(TYROS_ENABLE_VST2 "Enable VST2 DLL hosting (requires external VST2 SDK headers)" OFF)

set(TYROS_PLUGINHOST_VST 0)
if(TYROS_ENABLE_VST2)
    find_path(VST2_SDK_INCLUDE_DIR
        NAMES pluginterfaces/vst2.x/aeffect.h
        HINTS "${VST2_SDK_DIR}" "$ENV{VST2_SDK_DIR}"
    )
    if(NOT VST2_SDK_INCLUDE_DIR)
        message(FATAL_ERROR
            "TYROS_ENABLE_VST2=ON, but pluginterfaces/vst2.x/aeffect.h was not found. "
            "Set VST2_SDK_DIR to the root of your authorized legacy VST2 SDK.")
    endif()
    set(TYROS_PLUGINHOST_VST 1)
    message(STATUS "Tyros Arranger: VST2 hosting enabled; SDK headers: ${VST2_SDK_INCLUDE_DIR}")
else()
    message(STATUS "Tyros Arranger: VST2 hosting disabled; build remains VST3-compatible.")
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TyrosArrangerVST
    COMPANY_NAME "YourStudio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Tyrs
    PLUGIN_CODE Tarr
    FORMATS VST3 Standalone
    PRODUCT_NAME "Tyros Arranger"
)

target_sources(TyrosArrangerVST PRIVATE
    Source/ChordDetector.h
    Source/StyParser.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_compile_definitions(TyrosArrangerVST PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_VST=${TYROS_PLUGINHOST_VST}
)

if(TYROS_PLUGINHOST_VST)
    target_include_directories(TyrosArrangerVST PRIVATE "${VST2_SDK_INCLUDE_DIR}")
endif()

target_link_libraries(TyrosArrangerVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
