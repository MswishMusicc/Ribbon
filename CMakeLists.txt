cmake_minimum_required(VERSION 3.22)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")   # Apple silicon and Intel in one file
endif()
project(RIBBONS VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # no extra runtime install needed
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 51d11a2be6d5c97ccf12b4e5e827006e19f0555a) # 8.0.4
FetchContent_MakeAvailable(JUCE)

option(RIBBONS_STANDALONE "Also build the standalone app" ON)
option(RIBBONS_TESTS "Build the test program" ON)
set(FORMATS VST3)
if(APPLE)
  list(APPEND FORMATS AU)   # Logic Pro loads Audio Units, not VST3
  enable_language(OBJC OBJCXX)
endif()
if(RIBBONS_STANDALONE)
  list(APPEND FORMATS Standalone)
endif()

juce_add_plugin(RIBBONS
  COMPANY_NAME "W.I.S.H" BUNDLE_ID com.wish.ribbons
  PLUGIN_MANUFACTURER_CODE Wish PLUGIN_CODE Rbbn
  FORMATS ${FORMATS} PRODUCT_NAME "RIBBONS"
  DESCRIPTION "Vintage ribbon microphone"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Fx EQ AU_MAIN_TYPE kAudioUnitType_Effect
  MICROPHONE_PERMISSION_ENABLED TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(RibbonsAssets SOURCES
  Assets/Cinzel-Bold.ttf Assets/Cinzel-Black.ttf Assets/Poppins-SemiBold.ttf)

set(RIBBONS_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(RIBBONS_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(UNIX AND NOT APPLE AND NOT RIBBONS_STANDALONE)
  list(APPEND RIBBONS_DEFS JUCE_ALSA=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()

target_sources(RIBBONS PRIVATE ${RIBBONS_SOURCES})
target_compile_definitions(RIBBONS PUBLIC ${RIBBONS_DEFS})
target_link_libraries(RIBBONS PRIVATE RibbonsAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(RIBBONS_TESTS)
  juce_add_console_app(RibbonsTests PRODUCT_NAME "RibbonsTests")
  target_sources(RibbonsTests PRIVATE Tests/Main.cpp ${RIBBONS_SOURCES})
  target_include_directories(RibbonsTests PRIVATE Source)
  target_compile_definitions(RibbonsTests PRIVATE ${RIBBONS_DEFS} JucePlugin_Name="RIBBONS" JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(RibbonsTests PRIVATE RibbonsAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
