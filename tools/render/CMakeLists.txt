# The panel as a picture, headless (Linux):  cmake -S tools/render -B build-render -DDP_JUCE_DIR=/path/to/JUCE
cmake_minimum_required(VERSION 3.22)
project(DPRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(DP_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(DP_JUCE_DIR)
    add_subdirectory(${DP_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(DP_SOURCES ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/Art.cpp ${R}/src/Metal.cpp
    ${R}/dsp/dampf.c ${R}/dsp/params.c ${R}/dsp/params_data.c ${R}/dsp/presets.c)
juce_add_binary_data(DPRenderData SOURCES ${R}/fonts/DejaVuSansCondensed.ttf ${R}/fonts/DejaVuSansCondensed-Bold.ttf)
set(DP_DEFS
    JucePlugin_Name="DAMPF" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

juce_add_console_app(dp_render PRODUCT_NAME "dp_render")
target_sources(dp_render PRIVATE render.cpp ${DP_SOURCES})
target_include_directories(dp_render PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(dp_render PRIVATE ${DP_DEFS})
target_link_libraries(dp_render PRIVATE DPRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the window's size kept, the layers' data and the patch saved with the project, the outs, the MIDI (ui_test.cpp)
juce_add_console_app(dp_ui_test PRODUCT_NAME "dp_ui_test")
target_sources(dp_ui_test PRIVATE ui_test.cpp ${DP_SOURCES})
target_include_directories(dp_ui_test PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(dp_ui_test PRIVATE ${DP_DEFS})
target_link_libraries(dp_ui_test PRIVATE DPRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the demo film, played and filmed by the plugin itself (film.cpp); cut with edit_film.py
juce_add_console_app(dp_film PRODUCT_NAME "dp_film")
target_sources(dp_film PRIVATE film.cpp ${DP_SOURCES})
target_include_directories(dp_film PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(dp_film PRIVATE ${DP_DEFS})
target_link_libraries(dp_film PRIVATE DPRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)
