cmake_minimum_required(VERSION 3.22)

# must come before project(), or the build targets the macOS version it was built on
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(Diode77 VERSION 0.1.11)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: use a local checkout if -DJUCE_DIR=... is given, otherwise download it
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(D77_FORMATS AU VST3 Standalone)
elseif(WIN32)
    set(D77_FORMATS VST3 Standalone)
else()
    set(D77_FORMATS VST3 LV2 Standalone)
endif()

# Copy the built plug-ins into the user's plug-in folders (turned off on the build servers)
option(D77_COPY_PLUGINS "Copy plug-ins to the plug-in folders after building" ON)

juce_add_plugin(Diode77
    COMPANY_NAME "Transistor Labs"
    PLUGIN_MANUFACTURER_CODE Trlb
    PLUGIN_CODE Dk77
    FORMATS ${D77_FORMATS}
    LV2URI "urn:transistorlabs:diode77"
    PRODUCT_NAME "Diode 77"
    BUNDLE_ID com.transistorlabs.diode77
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Drum
    COPY_PLUGIN_AFTER_BUILD ${D77_COPY_PLUGINS})

# the panel pictures and fonts
juce_add_binary_data(Diode77Assets SOURCES
    Assets/panel.jpg Assets/knob.png Assets/fader.png Assets/key_up.png Assets/key_down.png
    Assets/start_up.png Assets/start_down.png Assets/switch_nub.png Assets/button_black.png
    Assets/fonts/Inter-Bold.otf Assets/fonts/DejaVuSerif-BoldItalic.ttf Assets/fonts/DejaVuSans-Bold.ttf)

# the circuit engine (engine/core, GNU AGPLv3) and the KPR-77 voices
target_sources(Diode77 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Lcd.cpp
    Source/Sequencer.cpp
    Source/dsp/KprEngine.cpp
    engine/core/circuit.cpp
    engine/core/oversampler.cpp)
target_include_directories(Diode77 PRIVATE engine/core)

target_compile_definitions(Diode77 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Diode77
    PRIVATE
        juce::juce_audio_utils
        Diode77Assets
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional: renders the panel to PNGs (tools/snapshot.cpp), for the manual
option(D77_BUILD_SNAPSHOT "Build the panel snapshot tool" OFF)
if(D77_BUILD_SNAPSHOT)
    juce_add_console_app(Diode77Snapshot PRODUCT_NAME "Diode77Snapshot")
    target_sources(Diode77Snapshot PRIVATE tools/snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Lcd.cpp Source/Sequencer.cpp
        Source/dsp/KprEngine.cpp engine/core/circuit.cpp engine/core/oversampler.cpp)
    target_include_directories(Diode77Snapshot PRIVATE engine/core)
    target_compile_definitions(Diode77Snapshot PRIVATE JucePlugin_Name="Diode 77" JucePlugin_VersionString="${PROJECT_VERSION}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(Diode77Snapshot PRIVATE juce::juce_audio_utils Diode77Assets juce::juce_recommended_config_flags)

    juce_add_console_app(Diode77SeqTest PRODUCT_NAME "Diode77SeqTest")
    target_sources(Diode77SeqTest PRIVATE tools/seq_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Lcd.cpp Source/Sequencer.cpp
        Source/dsp/KprEngine.cpp engine/core/circuit.cpp engine/core/oversampler.cpp)
    target_include_directories(Diode77SeqTest PRIVATE engine/core)
    target_compile_definitions(Diode77SeqTest PRIVATE JucePlugin_Name="Diode 77" JucePlugin_VersionString="${PROJECT_VERSION}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(Diode77SeqTest PRIVATE juce::juce_audio_utils Diode77Assets juce::juce_recommended_config_flags)
endif()
