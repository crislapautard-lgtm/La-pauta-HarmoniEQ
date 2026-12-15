cmake_minimum_required(VERSION 3.22)
project(LaPautaHarmoniEQ VERSION 1.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

option(HQ_BUILD_TESTS "Compilar las pruebas del motor y la interfaz" OFF)

juce_add_plugin(LaPautaHarmoniEQ
    COMPANY_NAME "La Pauta"
    BUNDLE_ID "com.lapauta.harmonieq"
    PLUGIN_MANUFACTURER_CODE LpRd
    PLUGIN_CODE HpEq
    FORMATS VST3
    PRODUCT_NAME "La Pauta HarmoniEQ"
    DESCRIPTION "Six-band harmonic processor and exciter"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(LaPautaHarmoniEQ)

target_sources(LaPautaHarmoniEQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)
target_compile_definitions(LaPautaHarmoniEQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(LaPautaHarmoniEQ PRIVATE
    juce::juce_audio_processors
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

if(HQ_BUILD_TESTS)
    juce_add_console_app(HarmoniEQTests)
    juce_generate_juce_header(HarmoniEQTests)
    target_sources(HarmoniEQTests PRIVATE
        tests/Tests.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
    )
    target_include_directories(HarmoniEQTests PRIVATE Source)
    target_compile_definitions(HarmoniEQTests PRIVATE
        JucePlugin_Name="La Pauta HarmoniEQ"
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
    )
    target_link_libraries(HarmoniEQTests PRIVATE
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
    enable_testing()
    add_test(NAME HarmoniEQ COMMAND HarmoniEQTests)
endif()
