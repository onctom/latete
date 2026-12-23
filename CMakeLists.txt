cmake_minimum_required(VERSION 3.22)

project(LaTete
    VERSION 1.0.0
    DESCRIPTION "Vintage classic rock amp head with a clear, warm tube voice and crunchy blues-rock drive, inspired by a famous classic rock amp head"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

#===============================================================================
# Options
#===============================================================================
option(LATETE_BUILD_TOOLS "Build the off-screen GUI preview tool" OFF)
option(LATETE_BUILD_TESTS "Build the DSP and processor smoke tests" OFF)
option(LATETE_ENABLE_LV2 "Also build an LV2 plug-in on Linux" OFF)

#===============================================================================
# JUCE (local checkout if available, otherwise fetched from GitHub)
#===============================================================================
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH
    "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used.")

if (NOT JUCE_DIR)
    if (EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    elseif (EXISTS "$ENV{USERPROFILE}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{USERPROFILE}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    endif()
endif()

if (JUCE_DIR)
    message(STATUS "LaTete: using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message(STATUS "LaTete: fetching JUCE 9.0.7 from GitHub")
    include(FetchContent)

    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)

    FetchContent_MakeAvailable(JUCE)
endif()

#===============================================================================
# Plug-in formats
#===============================================================================
set(LATETE_PLUGIN_FORMATS VST3 Standalone)

if (APPLE)
    list(APPEND LATETE_PLUGIN_FORMATS AU)
endif()

if (UNIX AND NOT APPLE AND LATETE_ENABLE_LV2)
    list(APPEND LATETE_PLUGIN_FORMATS LV2)
endif()

#===============================================================================
# Sources
#===============================================================================
set(LATETE_SOURCES
    Source/Parameters.cpp
    Source/dsp/Pedalboard.cpp
    Source/dsp/AmpEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp
    Source/ui/Knob.cpp
    Source/ui/ToggleSwitch.cpp
    Source/ui/Lamp.cpp
    Source/ui/PedalboardPanel.cpp
    Source/ui/PedalboardButton.cpp
    Source/ui/MainPanel.cpp)

set(LATETE_HEADERS
    Source/Parameters.h
    Source/Version.h
    Source/dsp/Biquad.h
    Source/dsp/Pedalboard.h
    Source/dsp/AmpEngine.h
    Source/PluginProcessor.h
    Source/PluginEditor.h
    Source/ui/Theme.h
    Source/ui/Knob.h
    Source/ui/ToggleSwitch.h
    Source/ui/Lamp.h
    Source/ui/PedalboardPanel.h
    Source/ui/PedalboardButton.h
    Source/ui/MainPanel.h)

#===============================================================================
# Embedded skin, brand asset and typefaces
#===============================================================================
juce_add_binary_data(LaTeteAssets
    HEADER_NAME LaTeteAssets.h
    NAMESPACE   LaTeteAssets
    SOURCES
        Assets/LaTeteSkin.jpg
        Assets/PedalboardSkin.jpg
        Assets/onctom_logo.png
        Assets/fonts/BarlowCondensed-Medium.ttf
        Assets/fonts/BarlowCondensed-SemiBold.ttf)

#===============================================================================
# Plug-in target
#===============================================================================
juce_add_plugin(LaTete
    COMPANY_NAME              "oncTom"
    BUNDLE_ID                 "com.onctom.latete"
    PRODUCT_NAME              "LaTete"
    PLUGIN_NAME               "LaTete"
    DESCRIPTION               "Vintage classic rock amp head with a clear, warm tube voice and crunchy blues-rock drive, inspired by a famous classic rock amp head"
    VERSION                   ${PROJECT_VERSION}
    BUILD_VERSION             ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE  Onct
    PLUGIN_CODE               LttA
    IS_SYNTH                  FALSE
    IS_MIDI_EFFECT            FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    VST3_CATEGORIES           "Fx|Distortion"
    AU_MAIN_TYPE              "kAudioUnitType_Effect"
    LV2URI                    "urn:onctom:latete"
    ICON_BIG                  "Assets/onctom_logo.png"
    ICON_SMALL                "Assets/onctom_logo.png"
    FORMATS                   ${LATETE_PLUGIN_FORMATS}
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(LaTete PRIVATE ${LATETE_SOURCES} ${LATETE_HEADERS})
target_include_directories(LaTete PRIVATE Source)

target_compile_definitions(LaTete PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(LaTete
    PRIVATE
        LaTeteAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

#===============================================================================
# Developer tools
#===============================================================================
if (LATETE_BUILD_TOOLS)
    juce_add_console_app(LaTetePreview
        PRODUCT_NAME "LaTetePreview")

    target_sources(LaTetePreview PRIVATE
        Tools/PreviewRender.cpp
        ${LATETE_SOURCES}
        ${LATETE_HEADERS})

    target_include_directories(LaTetePreview PRIVATE Source)

    target_compile_definitions(LaTetePreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1)

    target_link_libraries(LaTetePreview
        PRIVATE
            LaTeteAssets
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

if (LATETE_BUILD_TESTS)
    juce_add_console_app(LaTeteTests
        PRODUCT_NAME "LaTeteTests")

    target_sources(LaTeteTests PRIVATE
        Tests/SmokeTests.cpp
        ${LATETE_SOURCES}
        ${LATETE_HEADERS})

    target_include_directories(LaTeteTests PRIVATE Source)

    target_compile_definitions(LaTeteTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1)

    target_link_libraries(LaTeteTests
        PRIVATE
            LaTeteAssets
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    enable_testing()
    add_test(NAME LaTeteSmoke COMMAND LaTeteTests)
endif()

#===============================================================================
# Install rules
#===============================================================================
# Plug-in artefacts live in the build tree under LaTete_artefacts/ and are
# copied into DAW plug-in folders by the helper scripts in Scripts/.
