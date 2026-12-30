cmake_minimum_required(VERSION 3.22)

project(CYBER_ROOM_REF VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CyberRoomRef
    COMPANY_NAME "CyberAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Cybr
    PLUGIN_CODE CrRf
    FORMATS VST3 Standalone
    PRODUCT_NAME "CyberRoomRef"
)

target_sources(CyberRoomRef
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/CustomLookAndFeel.h
        Source/CustomLookAndFeel.cpp
        Source/CalibrationEngine.h
        Source/CalibrationEngine.cpp
        Source/HeadphoneProfiles.h
        Source/HeadphoneProfiles.cpp
        Source/PresetManager.h
        Source/PresetManager.cpp
)

target_compile_definitions(CyberRoomRef
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(CyberRoomRef
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_add_gui_app(CyberRoomMeasure
    COMPANY_NAME "CyberAudio"
    PRODUCT_NAME "CyberRoomMeasure"
    VERSION 1.0.0
)

target_sources(CyberRoomMeasure PRIVATE Source/RoomMeasureApp.cpp)
target_compile_definitions(CyberRoomMeasure PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(CyberRoomMeasure
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
