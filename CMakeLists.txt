cmake_minimum_required(VERSION 3.22)

project(AlphaBass8 VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

if(MSVC)
    # Static runtime: the plugin does not depend on an installed VC++ redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(ALPHA_BUILD_TESTS "Build the offline test harness" OFF)
option(ALPHA_BUILD_CLAP "Build the CLAP format" ON)
set(ALPHA_JUCE_PATH "" CACHE PATH "Optional path to a local JUCE checkout")
set(ALPHA_CLAP_EXT_PATH "" CACHE PATH "Optional path to a local clap-juce-extensions checkout")

include(FetchContent)
if(ALPHA_JUCE_PATH)
    add_subdirectory(${ALPHA_JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(ALPHA_BUILD_CLAP)
    if(ALPHA_CLAP_EXT_PATH)
        add_subdirectory(${ALPHA_CLAP_EXT_PATH} clap_juce_extensions EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(clap_juce_extensions
            GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
            GIT_TAG        1a1f724153f7fe9960804b045d8d708f3eb29ac3
            GIT_SUBMODULES_RECURSE TRUE)
        FetchContent_MakeAvailable(clap_juce_extensions)
    endif()
endif()

set(ALPHA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ALPHA_FORMATS AU)
endif()

juce_add_plugin(AlphaBass8
    COMPANY_NAME                "Alpha"
    COMPANY_WEBSITE             "https://github.com/djfabiobachata/Alpha-Bass8"
    BUNDLE_ID                   com.alpha.alphabass8
    PRODUCT_NAME                "Alpha Bass8"
    PLUGIN_MANUFACTURER_CODE    Alph
    PLUGIN_CODE                 Ab8s
    FORMATS                     ${ALPHA_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    MICROPHONE_PERMISSION_ENABLED FALSE
    VST3_CATEGORIES             Instrument Synth Generator
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    DESCRIPTION                 "Bassline generator and bass synth")

juce_add_binary_data(AlphaBass8Assets
    HEADER_NAME AlphaAssets.h
    NAMESPACE   AlphaAssets
    SOURCES
        Resources/fonts/Anton-Regular.ttf
        Resources/fonts/AnonymousPro-Bold.ttf
        Resources/fonts/FiraSans-SemiBold.ttf)

set(ALPHA_SOURCES
    Source/PluginProcessor.cpp
    Source/Params.cpp
    Source/Presets.cpp
    Source/engine/Genres.cpp
    Source/engine/Generator.cpp
    Source/gui/AlphaLookAndFeel.cpp
    Source/gui/Widgets.cpp
    Source/gui/PluginEditor.cpp)

target_sources(AlphaBass8 PRIVATE ${ALPHA_SOURCES})
target_include_directories(AlphaBass8 PRIVATE Source)

set(ALPHA_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_XRANDR=0
    JUCE_USE_XINERAMA=0
    JUCE_USE_XSHM=0
    JUCE_USE_XRENDER=0
    JUCE_USE_XCURSOR=0
    JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0
    ALPHA_VERSION_STRING="${PROJECT_VERSION}")

target_compile_definitions(AlphaBass8 PUBLIC ${ALPHA_DEFINITIONS})

target_link_libraries(AlphaBass8
    PRIVATE
        AlphaBass8Assets
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(ALPHA_BUILD_CLAP)
    clap_juce_extensions_plugin(TARGET AlphaBass8
        CLAP_ID "com.alpha.alphabass8"
        CLAP_FEATURES instrument synthesizer bass note-effect stereo)
endif()

if(ALPHA_BUILD_TESTS)
    juce_add_console_app(AlphaBass8Tests PRODUCT_NAME "AlphaBass8Tests")
    target_sources(AlphaBass8Tests PRIVATE tests/TestMain.cpp ${ALPHA_SOURCES})
    target_include_directories(AlphaBass8Tests PRIVATE Source)
    target_compile_definitions(AlphaBass8Tests PRIVATE ${ALPHA_DEFINITIONS}
        JucePlugin_Name="Alpha Bass8" ALPHA_TEST_BUILD=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(AlphaBass8Tests PRIVATE
        AlphaBass8Assets
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_recommended_config_flags)

    juce_add_console_app(AlphaBass8HostTest PRODUCT_NAME "AlphaBass8HostTest")
    target_sources(AlphaBass8HostTest PRIVATE tests/HostTest.cpp)
    target_compile_definitions(AlphaBass8HostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(AlphaBass8HostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
