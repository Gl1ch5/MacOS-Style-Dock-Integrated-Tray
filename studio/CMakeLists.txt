cmake_minimum_required(VERSION 3.20)
project(MacOSDockStudio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Path to extracted Microsoft.Web.WebView2 NuGet package (fetched automatically by build.ps1)
set(WEBVIEW2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/webview2" CACHE PATH "WebView2 SDK directory")

add_executable(dock-settings WIN32
    src/main.cpp
    src/resource.rc
)

target_include_directories(dock-settings PRIVATE
    "${WEBVIEW2_DIR}/build/native/include"
)

if(MSVC)
    target_compile_options(dock-settings PRIVATE /O2 /W3 /utf-8 /MT)
    target_link_libraries(dock-settings PRIVATE
        "${WEBVIEW2_DIR}/build/native/x64/WebView2LoaderStatic.lib"
        dwmapi
        ole32
        shell32
        user32
        gdi32
        advapi32
    )
else()
    target_link_libraries(dock-settings PRIVATE
        "${WEBVIEW2_DIR}/build/native/x64/WebView2Loader.dll.lib"
        dwmapi
        ole32
        shell32
        user32
        gdi32
        advapi32
    )
endif()
