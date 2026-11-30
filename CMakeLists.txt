cmake_minimum_required(VERSION 3.22)
project(MHAT VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MHAT_BUILD_TESTS "Compilar tests del nucleo (sin JUCE)" OFF)
option(MHAT_ONLY_TESTS  "Solo tests del nucleo: no descarga JUCE ni compila el plugin" OFF)

# Nucleo sin JUCE: patrones, MIDI, secuenciador. Se prueba con Tests/core_tests.cpp
set(MHAT_CORE_SOURCES
    Source/Midi/PatternOps.cpp
    Source/Midi/MidiFileIO.cpp
    Source/Midi/MidiEngine.cpp)

if(MHAT_BUILD_TESTS OR MHAT_ONLY_TESTS)
    enable_testing()
    add_executable(MHatCoreTests Tests/core_tests.cpp ${MHAT_CORE_SOURCES})
    target_include_directories(MHatCoreTests PRIVATE Source)
    add_test(NAME core COMMAND MHatCoreTests)
endif()

if(NOT MHAT_ONLY_TESTS)
    # JUCE se descarga automaticamente (version fijada para builds reproducibles)
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(MHAT
        COMPANY_NAME "DJ MICHEL"
        PRODUCT_NAME "M-HAT"
        PLUGIN_MANUFACTURER_CODE Djmi
        PLUGIN_CODE Mhat
        FORMATS VST3
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        VST3_CATEGORIES Instrument Synth
        COPY_PLUGIN_AFTER_BUILD FALSE)

    target_sources(MHAT PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Audio/AudioEngine.cpp
        Source/Sampler/SampleManager.cpp
        Source/Midi/MidiPatternEditor.cpp
        Source/UI/SamplesPage.cpp
        Source/UI/MidiPage.cpp
        Source/UI/PitchPage.cpp
        Source/UI/MixerPage.cpp
        Source/UI/MasterPage.cpp
        Source/Processing/PitchEngine.h
        Source/Processing/Compressor.h
        Source/Processing/EQ.h
        Source/Processing/Saturation.h
        Source/Processing/EffectsEngine.h
        ${MHAT_CORE_SOURCES})

    target_compile_definitions(MHAT PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(MHAT
        PRIVATE
            juce::juce_audio_utils
            juce::juce_audio_formats
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
cmake_minimum_required(VERSION .)
project(MyProject)

# Añadir la ruta de inclusión
target_include_directories(MyTarget PRIVATE ${CMAKE_SOURCE_DIR}/Processing)

# Añadir los archivos fuente
add_executable(MyTarget main.cpp Trigger.h AudioEngine.cpp SampleManager.cpp MidiPatternEditor.cpp PluginProcessor.cpp PluginEditor.cpp)
cmake --build . --target clean
