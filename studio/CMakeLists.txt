cmake_minimum_required(VERSION 3.20)
project(MacOSDockStudio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Resolve Microsoft.Web.WebView2 NuGet package downloaded by build.ps1
set(WEBVIEW2_PKG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/packages/Microsoft.Web.WebView2" CACHE PATH "WebView2 NuGet package directory")
set(WEBVIEW2_INCLUDE "${WEBVIEW2_PKG_DIR}/build/native/include")
set(WEBVIEW2_LIB_DIR "${WEBVIEW2_PKG_DIR}/build/native/x64")

if(NOT EXISTS "${WEBVIEW2_INCLUDE}/WebView2.h")
    message(FATAL_ERROR "WebView2.h not found in ${WEBVIEW2_INCLUDE}. Run ./build.ps1 first to fetch the NuGet SDK.")
endif()

add_executable(dock-settings WIN32
    src/main.cpp
    src/resource.rc
)

target_include_directories(dock-settings PRIVATE
    src
    "${WEBVIEW2_INCLUDE}"
)

target_compile_definitions(dock-settings PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

if(MSVC)
    target_compile_options(dock-settings PRIVATE /O2 /W3 /utf-8 /EHsc)
    set_property(TARGET dock-settings PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
endif()

target_link_libraries(dock-settings PRIVATE
    "${WEBVIEW2_LIB_DIR}/WebView2LoaderStatic.lib"
    dwmapi
    shell32
    ole32
    shlwapi
    user32
    gdi32
    gdiplus
    comdlg32
    uuid
    advapi32
    version
)
