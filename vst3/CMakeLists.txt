cmake_minimum_required(VERSION 3.25)
project(SpectrumAnalyzerVST3 CXX RC)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "")
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_USE_STATIC_CRT ON CACHE BOOL "" FORCE)
set(VST3_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../vst3sdk" CACHE PATH "VST3 SDK")
add_subdirectory("${VST3_SDK_DIR}" vst3sdk EXCLUDE_FROM_ALL)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_library(SpectrumAnalyzer MODULE
    plugin.cpp
    "${ROOT}/src/main.rc"
    "${VST3_SDK_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp")

target_include_directories(SpectrumAnalyzer PRIVATE
    compat
    "${ROOT}/src"
    "${ROOT}/src/rc"
    "${ROOT}/libraries"
    "${ROOT}/libraries/win"
    "${VST3_SDK_DIR}")

target_compile_features(SpectrumAnalyzer PRIVATE cxx_std_17)
target_compile_definitions(SpectrumAnalyzer PRIVATE _CRT_SECURE_NO_WARNINGS DBG=0 _WINDLL)
target_compile_options(SpectrumAnalyzer PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/permissive /W3>)
target_link_libraries(SpectrumAnalyzer PRIVATE
    sdk opengl32 glu32 gdi32 user32 advapi32 comctl32 comdlg32 shell32 ole32 msimg32 shlwapi uxtheme)
# the manifest is already part of src/main.rc
target_link_options(SpectrumAnalyzer PRIVATE /MANIFEST:NO)

set_target_properties(SpectrumAnalyzer PROPERTIES
    OUTPUT_NAME "Spectrum Analyzer Blue"
    PREFIX ""
    SUFFIX ".vst3")

# standard VST3 bundle layout: <name>.vst3/Contents/x86_64-win/<name>.vst3
set(BUNDLE "${CMAKE_BINARY_DIR}/bundle/Spectrum Analyzer Blue.vst3/Contents/x86_64-win")
set_target_properties(SpectrumAnalyzer PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${BUNDLE}")
