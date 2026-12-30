#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <wrl.h>
#include <WebView2.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "resource.h"

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {

constexpr wchar_t kWindowClass[] = L"MacOSDockStudioWindow";
constexpr wchar_t kWindowTitle[] = L"MacOS Dock Studio";
constexpr wchar_t kMutexName[] = L"Local\\MacOSDockStudioSingleInstance";
constexpr wchar_t kPipeName[] = L"\\\\.\\pipe\\MacOSDockIPC";

HWND g_hwnd = nullptr;
ComPtr<ICoreWebView2Controller> g_controller;
ComPtr<ICoreWebView2> g_webview;

std::wstring Utf8ToWide(std::string const& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n);
    return out;
}

std::string WideToUtf8(std::wstring const& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring GetConfigDir() {
    PWSTR localAppData = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData))) {
        dir = std::wstring(localAppData) + L"\\MacOSDock";
        CoTaskMemFree(localAppData);
        CreateDirectoryW(dir.c_str(), nullptr);
    }
    return dir;
}

std::wstring GetConfigPath() {
    std::wstring dir = GetConfigDir();
    return dir.empty() ? L"" : (dir + L"\\config.json");
}

std::string ReadFileUtf8(std::wstring const& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void WriteFileUtf8(std::wstring const& path, std::string const& content) {
    if (path.empty()) return;
    std::wstring tmp = path + L".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return;
        out.write(content.data(), (std::streamsize)content.size());
    }
    MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

// Send a single-line request to the Windhawk mod's Named Pipe server.
bool PipeRequest(std::string const& request, std::string& response) {
    response.clear();
    if (!WaitNamedPipeW(kPipeName, 120)) return false;

    HANDLE pipe = CreateFileW(
        kPipeName,
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr);
    if (pipe == INVALID_HANDLE_VALUE) return false;

    std::string payload = request + "\n";
    DWORD written = 0;
    BOOL ok = WriteFile(pipe, payload.data(), (DWORD)payload.size(), &written, nullptr);
    if (ok) {
        char buf[4096];
        DWORD read = 0;
        while (ReadFile(pipe, buf, sizeof(buf), &read, nullptr) && read > 0) {
            response.append(buf, read);
            if (response.find('\n') != std::string::npos) break;
        }
        while (!response.empty() && (response.back() == '\n' || response.back() == '\r')) {
            response.pop_back();
        }
    }
    CloseHandle(pipe);
    return ok && !response.empty();
}

std::string LoadEmbeddedHtml() {
    // Dev convenience: check ./ui/index.html next to exe first.
    wchar_t exePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH)) {
        std::wstring dir(exePath);
        size_t slash = dir.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            std::wstring devHtml = dir.substr(0, slash + 1) + L"ui\\index.html";
            std::string disk = ReadFileUtf8(devHtml);
            if (!disk.empty()) return disk;
        }
    }

    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_HTML_INDEX), RT_RCDATA);
    if (!res) return {};
    HGLOBAL data = LoadResource(nullptr, res);
    if (!data) return {};
    DWORD size = SizeofResource(nullptr, res);
    const char* ptr = static_cast<const char*>(LockResource(data));
    return (ptr && size) ? std::string(ptr, size) : std::string{};
}

// Extracts a raw JSON object value for key `"data": { ... }` from incoming WebView2 message.
std::string ExtractJsonObjectField(std::string const& json, std::string const& key) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find('{', pos + needle.size());
    if (pos == std::string::npos) return {};
    int depth = 0;
    bool inStr = false;
    for (size_t i = pos; i < json.size(); ++i) {
        char c = json[i];
        if (c == '"' && (i == 0 || json[i - 1] != '\\')) inStr = !inStr;
        if (inStr) continue;
        if (c == '{') depth++;
        else if (c == '}') {
            depth--;
            if (depth == 0) return json.substr(pos, i - pos + 1);
        }
    }
    return {};
}

std::string ExtractJsonStringField(std::string const& json, std::string const& key) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return {};
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) return {};
    size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return {};
    return json.substr(pos + 1, end - pos - 1);
}

void PostJsonToWebView(std::string const& json) {
    if (!g_webview) return;
    std::wstring w = Utf8ToWide(json);
    g_webview->PostWebMessageAsJson(w.c_str());
}

void SendInitState() {
    std::string resp;
    if (PipeRequest("GET", resp)) {
        PostJsonToWebView("{\"type\":\"init\",\"connected\":true,\"data\":" + resp + "}");
    } else {
        std::string local = ReadFileUtf8(GetConfigPath());
        if (local.empty()) local = "{}";
        PostJsonToWebView("{\"type\":\"init\",\"connected\":false,\"data\":" + local + "}");
    }
}

void HandleWebMessage(std::string const& msg) {
    std::string type = ExtractJsonStringField(msg, "type");
    if (type == "ready") {
        SendInitState();
        return;
    }
    if (type == "window") {
        std::string action = ExtractJsonStringField(msg, "action");
        if (action == "drag") {
            ReleaseCapture();
            SendMessageW(g_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        } else if (action == "minimize") {
            ShowWindow(g_hwnd, SW_MINIMIZE);
        } else if (action == "maximize") {
            ShowWindow(g_hwnd, IsZoomed(g_hwnd) ? SW_RESTORE : SW_MAXIMIZE);
        } else if (action == "close") {
            PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        }
        return;
    }
    if (type == "patch") {
        std::string data = ExtractJsonObjectField(msg, "data");
        if (data.empty()) return;
        std::string resp;
        bool ok = PipeRequest("PATCH " + data, resp);
        if (!ok) {
            // Persist locally even if Windhawk mod is not running yet.
            WriteFileUtf8(GetConfigPath(), data);
        }
        PostJsonToWebView(ok ? "{\"type\":\"status\",\"connected\":true}"
                             : "{\"type\":\"status\",\"connected\":false}");
        return;
    }
    if (type == "reset") {
        std::string resp;
        bool ok = PipeRequest("RESET", resp);
        DeleteFileW(GetConfigPath().c_str());
        if (ok) SendInitState();
        return;
    }
    if (type == "reload") {
        std::string resp;
        PipeRequest("RELOAD", resp);
        return;
    }
}

void ResizeWebView() {
    if (!g_controller || !g_hwnd) return;
    RECT rc{};
    GetClientRect(g_hwnd, &rc);
    g_controller->put_Bounds(rc);
}

void InitWebView(HWND hwnd) {
    std::wstring userDataDir = GetConfigDir();
    if (!userDataDir.empty()) userDataDir += L"\\WebView2Cache";

    CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        userDataDir.empty() ? nullptr : userDataDir.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [hwnd](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) return result;
                env->CreateCoreWebView2Controller(
                    hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [](HRESULT hr, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(hr) || !controller) return hr;
                            g_controller = controller;
                            g_controller->get_CoreWebView2(&g_webview);

                            // Set dark background before first paint to prevent white flash.
                            ComPtr<ICoreWebView2Controller2> c2;
                            if (SUCCEEDED(g_controller.As(&c2))) {
                                COREWEBVIEW2_COLOR bg{255, 10, 10, 10};
                                c2->put_DefaultBackgroundColor(bg);
                            }

                            ComPtr<ICoreWebView2Settings> settings;
                            if (SUCCEEDED(g_webview->get_Settings(&settings))) {
                                settings->put_AreDefaultContextMenusEnabled(FALSE);
                                settings->put_IsStatusBarEnabled(FALSE);
                                settings->put_IsZoomControlEnabled(FALSE);
                                settings->put_AreDevToolsEnabled(TRUE);
                            }

                            g_webview->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR raw = nullptr;
                                        if (SUCCEEDED(args->get_WebMessageAsJson(&raw)) && raw) {
                                            std::string utf8 = WideToUtf8(raw);
                                            CoTaskMemFree(raw);
                                            HandleWebMessage(utf8);
                                        }
                                        return S_OK;
                                    }).Get(),
                                nullptr);

                            ResizeWebView();
                            std::wstring html = Utf8ToWide(LoadEmbeddedHtml());
                            g_webview->NavigateToString(html.c_str());
                            return S_OK;
                        }).Get());
                return S_OK;
            }).Get());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_NCCALCSIZE:
            if (wParam == TRUE) return 0;  // Frameless window, full client area
            break;

        case WM_NCHITTEST: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd, &pt);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            constexpr int border = 6;
            bool left = pt.x < border;
            bool right = pt.x >= rc.right - border;
            bool top = pt.y < border;
            bool bottom = pt.y >= rc.bottom - border;
            if (top && left) return HTTOPLEFT;
            if (top && right) return HTTOPRIGHT;
            if (bottom && left) return HTBOTTOMLEFT;
            if (bottom && right) return HTBOTTOMRIGHT;
            if (left) return HTLEFT;
            if (right) return HTRIGHT;
            if (top) return HTTOP;
            if (bottom) return HTBOTTOM;
            return HTCLIENT;
        }

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 680;
            mmi->ptMinTrackSize.y = 540;
            return 0;
        }

        case WM_SIZE:
            ResizeWebView();
            return 0;

        case WM_DESTROY:
            if (g_controller) {
                g_controller->Close();
                g_controller.Reset();
            }
            g_webview.Reset();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND existing = FindWindowW(kWindowClass, nullptr)) {
            if (IsIconic(existing)) ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(10, 10, 10));
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);

    int w = 980, h = 720;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    g_hwnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        kWindowClass,
        kWindowTitle,
        WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU,
        sx, sy, w, h,
        nullptr, nullptr, hInstance, nullptr);

    // Windows 11 dark titlebar + native rounded corners
    BOOL dark = TRUE;
    DwmSetWindowAttribute(g_hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
    DWORD corner = 2 /* DWMWCP_ROUND */;
    DwmSetWindowAttribute(g_hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &corner, sizeof(corner));

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);
    InitWebView(g_hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}
