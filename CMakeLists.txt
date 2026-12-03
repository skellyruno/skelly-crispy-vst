cmake_minimum_required(VERSION 3.22)

project(Crisp VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Fetch JUCE ────────────────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE
)
if(DEFINED JUCE_PATH AND EXISTS "${JUCE_PATH}/CMakeLists.txt")
  add_subdirectory("${JUCE_PATH}" JUCE)
else()
  FetchContent_MakeAvailable(JUCE)
endif()
set(CRISPY_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND CRISPY_FORMATS AU)
endif()

# ── Plugin target ─────────────────────────────────────────────────────────────
juce_add_plugin(Crisp
    COMPANY_NAME            "Skell Audio"
    COMPANY_WEBSITE         ""
    BUNDLE_ID               "audio.skell.crispy"
    PLUGIN_MANUFACTURER_CODE SkAu
    PLUGIN_CODE             Crsy
    FORMATS                 ${CRISPY_FORMATS}
    PRODUCT_NAME            "Skell Crispy"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         "Fx" "Distortion" "Dynamics"
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

# ── Generate JuceHeader.h ─────────────────────────────────────────────────────
juce_generate_juce_header(Crisp)

# ── Sources ───────────────────────────────────────────────────────────────────
target_sources(Crisp
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# ── Compile definitions ───────────────────────────────────────────────────────
target_compile_definitions(Crisp
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_MODAL_LOOPS_PERMITTED=1
)

# Blender is an authoring tool only: embed the approved RGBA renders.
include(cmake/CrispySpiritAtlas.cmake)
crispy_resolve_spirit_atlas("${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}" crispy_spirit_atlas)
juce_add_binary_data(CrispyPlanetAssets HEADER_NAME CrispyPlanetData.h NAMESPACE CrispyPlanetData SOURCES
    Assets/Planets/planet0.png Assets/Planets/planet1.png Assets/Planets/planet2.png
    Assets/Planets/planet3.png Assets/Planets/planet4.png Assets/Spirit/flow.png "${crispy_spirit_atlas}")
target_link_libraries(Crisp PRIVATE CrispyPlanetAssets)

# ── Link libraries ────────────────────────────────────────────────────────────
target_link_libraries(Crisp
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

option(CRISPY_BUILD_TESTS "Build native regression and editor capture" ON)
if(CRISPY_BUILD_TESTS)
  enable_testing()
  add_executable(CrispyDSPTests tests/DSPTests.cpp)
  target_include_directories(CrispyDSPTests PRIVATE Source)
  add_test(NAME CrispyDSPTests COMMAND CrispyDSPTests)
  add_executable(CrispyShapeTests tests/ShapeTest.cpp)
  target_include_directories(CrispyShapeTests PRIVATE Source)
  add_test(NAME CrispyShapeTests COMMAND CrispyShapeTests)
  add_executable(CrispyPrecisionTests tests/PrecisionTest.cpp)
  target_include_directories(CrispyPrecisionTests PRIVATE Source)
  add_test(NAME CrispyPrecisionTests COMMAND CrispyPrecisionTests)
  add_executable(CrispyDynamicsTests tests/DynamicsTest.cpp)
  target_include_directories(CrispyDynamicsTests PRIVATE Source)
  add_test(NAME CrispyDynamicsTests COMMAND CrispyDynamicsTests)
  add_executable(CrispyGainCurveTests tests/GainCurveTest.cpp)
  target_include_directories(CrispyGainCurveTests PRIVATE Source)
  add_test(NAME CrispyGainCurveTests COMMAND CrispyGainCurveTests)
  add_executable(CrispyScalarGainCurveTests tests/GainCurveTest.cpp)
  target_include_directories(CrispyScalarGainCurveTests PRIVATE Source)
  target_compile_definitions(CrispyScalarGainCurveTests PRIVATE CRISPY_FORCE_SCALAR_GAIN=1)
  add_test(NAME CrispyScalarGainCurveTests COMMAND CrispyScalarGainCurveTests)
  add_executable(CrispyContourTests tests/ContourTest.cpp)
  target_include_directories(CrispyContourTests PRIVATE Source)
  add_test(NAME CrispyContourTests COMMAND CrispyContourTests)
  add_executable(CrispyWarmTests tests/WarmTest.cpp)
  target_include_directories(CrispyWarmTests PRIVATE Source)
  add_test(NAME CrispyWarmTests COMMAND CrispyWarmTests)
  add_executable(CrispyRefineTests tests/RefineTest.cpp)
  target_include_directories(CrispyRefineTests PRIVATE Source)
  add_test(NAME CrispyRefineTests COMMAND CrispyRefineTests)
  add_executable(CrispyCapture tests/Capture.cpp)
  target_include_directories(CrispyCapture PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Crisp_artefacts/JuceLibraryCode" Source)
  target_link_libraries(CrispyCapture PRIVATE Crisp CrispyPlanetAssets)
  # Reuse the shared-code archive instead of compiling every JUCE module again.
  target_include_directories(CrispyCapture PRIVATE "$<TARGET_PROPERTY:Crisp,INCLUDE_DIRECTORIES>")
  target_compile_definitions(CrispyCapture PRIVATE "$<TARGET_PROPERTY:Crisp,COMPILE_DEFINITIONS>")
  target_compile_definitions(CrispyCapture PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  if(DEFINED SKELLCORE_PATH AND EXISTS "${SKELLCORE_PATH}/include/SkellCore/HeadlessUIRenderer.h")
    target_include_directories(CrispyCapture PRIVATE "${SKELLCORE_PATH}/include")
    target_compile_definitions(CrispyCapture PRIVATE CRISPY_SKELLCORE=1)
  endif()
  if(DEFINED QUICK4_PATH AND EXISTS "${QUICK4_PATH}/include/quick4/AudioAB.h")
    target_include_directories(CrispyCapture PRIVATE "${QUICK4_PATH}/include")
    target_compile_definitions(CrispyCapture PRIVATE CRISPY_QUICK4=1)
  endif()
endif()
