# SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)
# macOS: without this a build only runs on the system it was made on, or later. Before project()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS the build runs on")
project(diapason VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DIAPASON_PLUGIN "Build the plugin (VST3, LV2, AU on macOS, standalone)" ON)
option(DIAPASON_CLAP "Build the CLAP format through clap-juce-extensions" ON)

# Dependencies, downloaded at configure time and pinned to exact commits. To build from local
# copies instead: -DFETCHCONTENT_SOURCE_DIR_JUCE=<path> -DFETCHCONTENT_SOURCE_DIR_CLAP_JUCE_EXTENSIONS=<path>
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 654bdbc7a9db0dae90849b44abe91f339e9f0768 # 9.0.6
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(juce)

# --- measurement core: no JUCE dependency -----------------------------------------------
add_library(diapason_core STATIC core/src/analyzer.cpp core/src/strobe.cpp)
target_include_directories(diapason_core PUBLIC core/include)
if(MSVC)
    target_compile_options(diapason_core PRIVATE /W4 /fp:precise)
else()
    target_compile_options(diapason_core PRIVATE -Wall -Wextra)
endif()

# --- core tests: synthetic signals with a known answer -------------------------------------
enable_testing()
foreach(part strobe analyzer)
    add_executable(diapason_${part}_test core/tests/${part}_test.cpp)
    target_link_libraries(diapason_${part}_test PRIVATE diapason_core)
    if(MSVC)
        target_compile_options(diapason_${part}_test PRIVATE /W4 /fp:precise)
    endif()
    add_test(NAME ${part} COMMAND diapason_${part}_test)
endforeach()

# --- plugin ----------------------------------------------------------------------------------
if(DIAPASON_PLUGIN)
    set(diapason_formats VST3 LV2 Standalone)
    if(APPLE)
        list(APPEND diapason_formats AU)
    endif()

    juce_add_plugin(diapason_plugin
        PRODUCT_NAME "diapason"
        COMPANY_NAME "diapason"
        ICON_BIG plugin/icon/diapason.png # drawn by tools/icon.py
        BUNDLE_ID "org.diapason.tuner"
        # macOS refuses the input, without asking, to an application that does not say why it wants it
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "diapason listens to your instrument to tune it."
        PLUGIN_MANUFACTURER_CODE Diap
        PLUGIN_CODE Dpsn
        FORMATS ${diapason_formats}
        LV2URI "urn:diapason:tuner"
        AU_MAIN_TYPE kAudioUnitType_Effect
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        VST3_CATEGORIES Fx Analyzer
        COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(diapason_plugin PRIVATE
        plugin/PluginProcessor.cpp plugin/PluginEditor.cpp plugin/Language.cpp plugin/Look.cpp plugin/Views.cpp)
    if(WIN32)
        # announcements as UI Automation notifications, not JUCE's SAPI voice
        target_sources(diapason_plugin PRIVATE plugin/AnnounceWindows.cpp)
    endif()
    # Panel lettering, SIL Open Font License 1.1 (plugin/fonts/OFL-*.txt)
    juce_add_binary_data(diapason_fonts NAMESPACE DiapasonFonts SOURCES
        plugin/fonts/BarlowSemiCondensed-Medium.ttf
        plugin/fonts/BarlowSemiCondensed-SemiBold.ttf
        plugin/fonts/B612Mono-Regular.ttf)
    # The interface's languages besides English, one file each named by its ISO 639-1 code: a file
    # added there is a language added (see plugin/Language.h)
    file(GLOB diapason_languages CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/plugin/lang/*.txt)
    juce_add_binary_data(diapason_lang NAMESPACE DiapasonLang HEADER_NAME DiapasonLang.h SOURCES ${diapason_languages})
    target_compile_definitions(diapason_plugin PUBLIC
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(diapason_plugin PRIVATE
        diapason_core
        diapason_fonts
        diapason_lang
        juce::juce_audio_utils
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

    if(DIAPASON_CLAP)
        FetchContent_Declare(clap_juce_extensions
            GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
            GIT_TAG 3837f4a6ed2ab0ba46aba69ae5b7041c7c64ce74
            EXCLUDE_FROM_ALL)
        FetchContent_MakeAvailable(clap_juce_extensions)
        clap_juce_extensions_plugin(TARGET diapason_plugin
            CLAP_ID "org.diapason.tuner"
            CLAP_FEATURES audio-effect analyzer)
    endif()

    # The plugin binaries only export their entry points and nothing links against them: no
    # import library or exports file beside the bundles (hosts such as Carla take loose files in
    # the LV2 folder for broken bundles).
    if(MSVC)
        foreach(format_target diapason_plugin_VST3 diapason_plugin_LV2 diapason_plugin_CLAP)
            if(TARGET ${format_target})
                target_link_options(${format_target} PRIVATE /NOIMPLIB /NOEXP)
            endif()
        endforeach()
    endif()
endif()
