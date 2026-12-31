cmake_minimum_required(VERSION 3.22)
project(DragonThree VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  # Enlaza el runtime de C++ dentro del plugin (no pide Visual C++ Redistributable)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(JUCE_DIR "" CACHE PATH "Carpeta de JUCE (vacío = descargar)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.14 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(DragonThree
  COMPANY_NAME "BY DRAGON"
  PLUGIN_MANUFACTURER_CODE Bydr
  PLUGIN_CODE Dr3s
  FORMATS VST3 Standalone
  PRODUCT_NAME "DRAGON THREE"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(DragonAssets SOURCES
  Assets/header.jpg Assets/dragon_izq.jpg Assets/dragon_der.jpg)

set(DRAGON_SOURCES
  Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SynthEngine.cpp
  Source/Voice.cpp Source/Effects.cpp Source/PresetManager.cpp)
target_sources(DragonThree PRIVATE ${DRAGON_SOURCES})
target_compile_definitions(DragonThree PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(DragonThree PRIVATE DragonAssets
  juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(DRAGON_TESTS "Compilar la prueba de audio" OFF)
if(DRAGON_TESTS)
  juce_add_console_app(DragonTest PRODUCT_NAME "DragonTest")
  target_sources(DragonTest PRIVATE tests/render_test.cpp)
  target_link_libraries(DragonTest PRIVATE DragonThree juce::juce_audio_utils)
endif()
