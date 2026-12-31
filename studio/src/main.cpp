#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <commoncontrols.h>
#include <commdlg.h>
#include <objidl.h>
#include <wrl.h>
#include <gdiplus.h>
#include "WebView2.h"
#include "resource.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {

constexpr wchar_t kWindowClass[] = L"MacOSDockStudioWnd";
constexpr wchar_t kMutexName[] = L"Local\\MacOSDockStudioSingleInstance";
constexpr wchar_t kPipeName[] = L"\\\\.\\pipe\\MacOSDockIPC";
constexpr wchar_t kWindhawkCli[] = L"C:\\Program Files\\Windhawk\\windhawk-cli.exe";
constexpr char kStudioVersion[] = "1.5.1";
constexpr UINT WM_PACK_MSG_READY = WM_APP + 10;
constexpr int kDefaultW = 1040;
constexpr int kDefaultH = 740;
constexpr int kMinW = 840;
constexpr int kMinH = 580;

HWND g_hwnd = nullptr;
ComPtr<ICoreWebView2Controller> g_controller;
ComPtr<ICoreWebView2> g_webview;
ULONG_PTR g_gdipToken = 0;

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), out.data(), len, nullptr, nullptr);
    return out;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), len);
    return out;
}

std::string ToLowerAscii(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

std::wstring ToLowerWide(std::wstring s) {
    for (wchar_t& c : s) c = (wchar_t)towlower(c);
    return s;
}

std::string JsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (unsigned char c : s) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back((char)c);
                }
        }
    }
    return out;
}

std::string Base64Encode(const uint8_t* data, size_t len) {
    static constexpr char kTbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)data[i]) << 16;
        if (i + 1 < len) v |= ((uint32_t)data[i + 1]) << 8;
        if (i + 2 < len) v |= (uint32_t)data[i + 2];
        out.push_back(kTbl[(v >> 18) & 0x3F]);
        out.push_back(kTbl[(v >> 12) & 0x3F]);
        out.push_back((i + 1 < len) ? kTbl[(v >> 6) & 0x3F] : '=');
        out.push_back((i + 2 < len) ? kTbl[v & 0x3F] : '=');
    }
    return out;
}

std::vector<uint8_t> Base64Decode(const std::string& in) {
    static const int kDec[256] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
        52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
        -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
        15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
        -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
        41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
    };
    std::vector<uint8_t> out;
    out.reserve(in.size() * 3 / 4);
    uint32_t val = 0;
    int valb = -8;
    for (unsigned char c : in) {
        int d = kDec[c];
        if (d == -1) continue;
        val = (val << 6) + d;
        valb += 6;
        if (valb >= 0) {
            out.push_back((uint8_t)((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}

std::wstring GetDataDir() {
    PWSTR local = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
        dir = std::wstring(local) + L"\\MacOSDock";
        CoTaskMemFree(local);
    } else {
        dir = L".";
    }
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::wstring GetIconsDir() {
    std::wstring dir = GetDataDir() + L"\\icons";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::wstring GetConfigPath() { return GetDataDir() + L"\\config.json"; }
std::wstring GetCustomIconsJsonPath() { return GetDataDir() + L"\\custom-icons.json"; }
std::wstring GetCustomIconsListPath() { return GetDataDir() + L"\\custom-icons.list"; }

std::wstring GetWebViewUserDataDir() {
    std::wstring dir = GetDataDir() + L"\\WebView2";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::string ReadTextFile(const std::wstring& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool WriteTextFileAtomic(const std::wstring& path, const std::string& content) {
    std::wstring tmp = path + L".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out.write(content.data(), (std::streamsize)content.size());
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

bool WriteBinaryFileAtomic(const std::wstring& path, const std::vector<uint8_t>& data) {
    std::wstring tmp = path + L".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out.write(reinterpret_cast<const char*>(data.data()), (std::streamsize)data.size());
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

std::string LoadEmbeddedPackManifest() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    PathRemoveFileSpecW(exePath);
    std::wstring devManifest = std::wstring(exePath) + L"\\pack-manifest.json";
    if (GetFileAttributesW(devManifest.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::string s = ReadTextFile(devManifest);
        if (!s.empty()) return s;
    }
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_PACK_MANIFEST), RT_RCDATA);
    if (!res) return {};
    HGLOBAL mem = LoadResource(nullptr, res);
    if (!mem) return {};
    DWORD sz = SizeofResource(nullptr, res);
    const char* ptr = static_cast<const char*>(LockResource(mem));
    return (ptr && sz > 0) ? std::string(ptr, sz) : std::string{};
}

void PostJsonFromAnyThread(std::string jsonUtf8) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return;
    auto* heap = new std::string(std::move(jsonUtf8));
    if (!PostMessageW(g_hwnd, WM_PACK_MSG_READY, 0, reinterpret_cast<LPARAM>(heap))) {
        delete heap;
    }
}

std::string RunWindhawkCliHidden(const std::wstring& args) {
    if (GetFileAttributesW(kWindhawkCli) == INVALID_FILE_ATTRIBUTES) return {};
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE hRead = nullptr, hWrite = nullptr;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return {};
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;

    PROCESS_INFORMATION pi{};
    std::wstring cmdLine = L"\"" + std::wstring(kWindhawkCli) + L"\" " + args;
    std::vector<wchar_t> cmdBuf(cmdLine.begin(), cmdLine.end());
    cmdBuf.push_back(L'\0');

    BOOL ok = CreateProcessW(
        nullptr, cmdBuf.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(hWrite);

    std::string out;
    if (ok) {
        char buf[4096];
        DWORD readBytes = 0;
        while (ReadFile(hRead, buf, sizeof(buf), &readBytes, nullptr) && readBytes > 0) {
            out.append(buf, readBytes);
        }
        WaitForSingleObject(pi.hProcess, 15000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    CloseHandle(hRead);
    return out;
}

std::vector<std::string> ExtractJsonStringArray(const std::string& json, const std::string& key) {
    std::vector<std::string> out;
    std::string needle = "\"" + key + "\":";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return out;
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) ++pos;
    if (pos >= json.size() || json[pos] != '[') return out;
    ++pos;
    while (pos < json.size()) {
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n' || json[pos] == ',')) ++pos;
        if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] != '"') break;
        ++pos;
        std::string item;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\' && pos + 1 < json.size()) {
                item.push_back(json[++pos]);
            } else {
                item.push_back(json[pos]);
            }
            ++pos;
        }
        if (pos < json.size() && json[pos] == '"') ++pos;
        if (!item.empty()) out.push_back(std::move(item));
    }
    return out;
}

std::string SanitizeModId(const std::string& id) {
    std::string out;
    for (unsigned char c : id) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '@' || c == '.') out.push_back((char)c);
    }
    return out;
}

std::string BuildPackStatusJson() {
    std::string manifest = LoadEmbeddedPackManifest();
    if (manifest.empty()) manifest = "{}";
    std::string cliOut = RunWindhawkCliHidden(L"mod list --json");
    bool cliOk = !cliOut.empty() && cliOut.find("\"mods\"") != std::string::npos;
    std::string installedJson = "[]";
    if (cliOk) {
        // Extract raw array or pass full JSON safely inside installed field
        installedJson = cliOut;
    }
    return std::string("{\"type\":\"packStatus\",\"version\":\"") + kStudioVersion +
           "\",\"cliAvailable\":" + (GetFileAttributesW(kWindhawkCli) != INVALID_FILE_ATTRIBUTES ? "true" : "false") +
           ",\"manifest\":" + manifest +
           ",\"installed\":" + (cliOk ? installedJson : "null") + "}";
}

void RunElevatedScriptAndRefresh(const std::string& psScript, const std::string& actionLabel) {
    std::thread([psScript, actionLabel]() {
        wchar_t tempDir[MAX_PATH]{};
        GetTempPathW(MAX_PATH, tempDir);
        wchar_t scriptPath[MAX_PATH]{};
        swprintf_s(scriptPath, L"%smacos-dock-pack-%lu.ps1", tempDir, (unsigned long)GetTickCount64());
        // Write UTF-8 script
        std::string fullScript = "$ErrorActionPreference = 'Continue'\r\n" + psScript + "\r\n";
        WriteTextFileAtomic(scriptPath, fullScript);

        std::wstring params = L"-NoProfile -ExecutionPolicy Bypass -File \"" + std::wstring(scriptPath) + L"\"";
        SHELLEXECUTEINFOW sei{};
        sei.cbSize = sizeof(sei);
        sei.fMask = SEE_MASK_NOCLOSEPROCESS;
        sei.hwnd = g_hwnd;
        sei.lpVerb = L"runas";
        sei.lpFile = L"powershell.exe";
        sei.lpParameters = params.c_str();
        sei.nShow = SW_HIDE;

        bool launched = ShellExecuteExW(&sei) != FALSE;
        DWORD exitCode = 1;
        if (launched && sei.hProcess) {
            WaitForSingleObject(sei.hProcess, 180000);
            GetExitCodeProcess(sei.hProcess, &exitCode);
            CloseHandle(sei.hProcess);
        }
        DeleteFileW(scriptPath);

        std::string doneMsg = std::string("{\"type\":\"packActionDone\",\"action\":\"") + JsonEscape(actionLabel) +
                              "\",\"ok\":" + ((launched && exitCode == 0) ? "true" : "false") +
                              ",\"cancelled\":" + (!launched ? "true" : "false") + "}";
        PostJsonFromAnyThread(std::move(doneMsg));
        PostJsonFromAnyThread(BuildPackStatusJson());
    }).detach();
}

std::string LoadEmbeddedHtml() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    PathRemoveFileSpecW(exePath);
    std::wstring devHtml = std::wstring(exePath) + L"\\ui\\index.html";
    if (GetFileAttributesW(devHtml.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::string s = ReadTextFile(devHtml);
        if (!s.empty()) return s;
    }
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_HTML_INDEX), RT_RCDATA);
    if (!res) return {};
    HGLOBAL mem = LoadResource(nullptr, res);
    if (!mem) return {};
    DWORD sz = SizeofResource(nullptr, res);
    const char* ptr = static_cast<const char*>(LockResource(mem));
    return (ptr && sz > 0) ? std::string(ptr, sz) : std::string{};
}

// ---------- GDI+ PNG / Icon encoding ----------

bool GetPngEncoderClsid(CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return false;
    std::vector<uint8_t> buf(size);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, info);
    for (UINT i = 0; i < num; ++i) {
        if (wcscmp(info[i].MimeType, L"image/png") == 0) {
            *pClsid = info[i].Clsid;
            return true;
        }
    }
    return false;
}

std::string BitmapToPngDataUrl(Gdiplus::Bitmap* bmp) {
    if (!bmp || bmp->GetLastStatus() != Gdiplus::Ok) return {};
    CLSID pngClsid{};
    if (!GetPngEncoderClsid(&pngClsid)) return {};
    ComPtr<IStream> stream;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) return {};
    if (bmp->Save(stream.Get(), &pngClsid, nullptr) != Gdiplus::Ok) return {};
    HGLOBAL hMem = nullptr;
    if (FAILED(GetHGlobalFromStream(stream.Get(), &hMem)) || !hMem) return {};
    SIZE_T sz = GlobalSize(hMem);
    void* ptr = GlobalLock(hMem);
    std::string result;
    if (ptr && sz > 0) {
        result = "data:image/png;base64," + Base64Encode(static_cast<const uint8_t*>(ptr), sz);
    }
    GlobalUnlock(hMem);
    return result;
}

// Draw HICON at its native resolution (up to 256x256) onto 32-bit ARGB, auto-cropping SHIL_JUMBO corner padding
std::string HIconToPngDataUrl(HICON hIcon, int requestedSize = 0) {
    if (!hIcon) return {};
    int size = requestedSize;
    if (size <= 0) {
        ICONINFO ii{};
        if (GetIconInfo(hIcon, &ii)) {
            BITMAP bm{};
            if (ii.hbmColor && GetObjectW(ii.hbmColor, sizeof(bm), &bm)) {
                size = (std::max)(bm.bmWidth, bm.bmHeight);
            } else if (ii.hbmMask && GetObjectW(ii.hbmMask, sizeof(bm), &bm)) {
                size = bm.bmWidth;
            }
            if (ii.hbmColor) DeleteObject(ii.hbmColor);
            if (ii.hbmMask) DeleteObject(ii.hbmMask);
        }
        if (size < 32) size = 64;
        if (size > 256) size = 256;
    }

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HDC screenDc = GetDC(nullptr);
    HDC memDc = CreateCompatibleDC(screenDc);
    HBITMAP dib = CreateDIBSection(screenDc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    std::string out;
    if (dib && bits) {
        memset(bits, 0, (size_t)size * size * 4);
        HGDIOBJ old = SelectObject(memDc, dib);
        DrawIconEx(memDc, 0, 0, hIcon, size, size, 0, nullptr, DI_NORMAL);
        SelectObject(memDc, old);

        const uint32_t* px = static_cast<const uint32_t*>(bits);
        int maxX = 0, maxY = 0;
        for (int y = 0; y < size; ++y) {
            const uint32_t* row = px + (size_t)y * size;
            for (int x = 0; x < size; ++x) {
                if ((row[x] >> 24) > 8) {
                    if (x > maxX) maxX = x;
                    if (y > maxY) maxY = y;
                }
            }
        }
        int contentExtent = (std::max)(maxX, maxY) + 1;
        if (size >= 128 && contentExtent >= 16 && contentExtent <= size / 2) {
            Gdiplus::Bitmap fullBmp(size, size, size * 4, PixelFormat32bppARGB, static_cast<BYTE*>(bits));
            Gdiplus::Bitmap cropped(contentExtent, contentExtent, PixelFormat32bppARGB);
            Gdiplus::Graphics g(&cropped);
            g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
            g.DrawImage(&fullBmp, 0, 0, 0, 0, contentExtent, contentExtent, Gdiplus::UnitPixel);
            out = BitmapToPngDataUrl(&cropped);
        } else {
            Gdiplus::Bitmap bmp(size, size, size * 4, PixelFormat32bppARGB, static_cast<BYTE*>(bits));
            out = BitmapToPngDataUrl(&bmp);
        }
    }
    if (dib) DeleteObject(dib);
    DeleteDC(memDc);
    ReleaseDC(nullptr, screenDc);
    return out;
}

std::string FileToPngDataUrl(const std::wstring& path) {
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return {};
    std::wstring low = ToLowerWide(path);
    if (low.size() >= 4 && low.substr(low.size() - 4) == L".ico") {
        HICON hIcon = nullptr;
        UINT iconId = 0;
        PrivateExtractIconsW(path.c_str(), 0, 256, 256, &hIcon, &iconId, 1, LR_DEFAULTCOLOR);
        if (!hIcon) hIcon = (HICON)LoadImageW(nullptr, path.c_str(), IMAGE_ICON, 256, 256, LR_LOADFROMFILE);
        if (!hIcon) hIcon = (HICON)LoadImageW(nullptr, path.c_str(), IMAGE_ICON, 128, 128, LR_LOADFROMFILE);
        if (hIcon) {
            std::string res = HIconToPngDataUrl(hIcon, 0);
            DestroyIcon(hIcon);
            return res;
        }
    }
    Gdiplus::Bitmap bmp(path.c_str());
    if (bmp.GetLastStatus() == Gdiplus::Ok) {
        return BitmapToPngDataUrl(&bmp);
    }
    return {};
}

// ---------- Live Windows Dock Apps Discovery ----------

struct DockAppInfo {
    std::string id;        // lowercase exe filename, e.g. "chrome.exe"
    std::string name;      // human display name
    std::string exePath;   // full path to exe
    std::string iconUrl;   // data:image/png;base64,...
    bool isPinned = false;
    bool isRunning = false;
};

std::wstring ResolveShortcutTarget(const std::wstring& lnkPath, std::wstring& iconPathOut, int& iconIndexOut) {
    ComPtr<IShellLinkW> sl;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl)))) return {};
    ComPtr<IPersistFile> pf;
    if (FAILED(sl.As(&pf))) return {};
    if (FAILED(pf->Load(lnkPath.c_str(), STGM_READ))) return {};
    wchar_t target[MAX_PATH]{};
    if (FAILED(sl->GetPath(target, MAX_PATH, nullptr, SLGP_RAWPATH))) return {};
    wchar_t iconLoc[MAX_PATH]{};
    int idx = 0;
    if (SUCCEEDED(sl->GetIconLocation(iconLoc, MAX_PATH, &idx)) && iconLoc[0]) {
        iconPathOut = iconLoc;
        iconIndexOut = idx;
    }
    return target;
}

std::string ExtractExeIconDataUrl(const std::wstring& exePath, const std::wstring& customIconLoc = L"", int iconIdx = 0) {
    HICON hIcon = nullptr;
    UINT iconId = 0;
    if (!customIconLoc.empty()) {
        wchar_t expanded[MAX_PATH]{};
        ExpandEnvironmentStringsW(customIconLoc.c_str(), expanded, MAX_PATH);
        PrivateExtractIconsW(expanded, iconIdx, 256, 256, &hIcon, &iconId, 1, LR_DEFAULTCOLOR);
    }
    if (!hIcon && !exePath.empty()) {
        PrivateExtractIconsW(exePath.c_str(), 0, 256, 256, &hIcon, &iconId, 1, LR_DEFAULTCOLOR);
    }
    if (!hIcon && !exePath.empty()) {
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(exePath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_SYSICONINDEX)) {
            ComPtr<IImageList> imgList;
            if (SUCCEEDED(SHGetImageList(SHIL_JUMBO, IID_PPV_ARGS(&imgList))) && imgList) {
                imgList->GetIcon(sfi.iIcon, ILD_TRANSPARENT, &hIcon);
            }
        }
    }
    if (!hIcon) {
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(exePath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON) && sfi.hIcon) {
            hIcon = sfi.hIcon;
        }
    }
    if (!hIcon) return {};
    std::string url = HIconToPngDataUrl(hIcon, 0);
    DestroyIcon(hIcon);
    return url;
}

std::string CleanExeDisplayName(const std::wstring& exePath, const std::wstring& fallbackStem) {
    DWORD handle = 0;
    DWORD sz = GetFileVersionInfoSizeW(exePath.c_str(), &handle);
    if (sz > 0) {
        std::vector<uint8_t> data(sz);
        if (GetFileVersionInfoW(exePath.c_str(), 0, sz, data.data())) {
            struct LangCp { WORD lang; WORD cp; };
            LangCp* trans = nullptr;
            UINT transLen = 0;
            if (VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", (void**)&trans, &transLen) && transLen >= sizeof(LangCp)) {
                wchar_t subBlock[128]{};
                swprintf_s(subBlock, L"\\StringFileInfo\\%04x%04x\\FileDescription", trans[0].lang, trans[0].cp);
                wchar_t* desc = nullptr;
                UINT descLen = 0;
                if (VerQueryValueW(data.data(), subBlock, (void**)&desc, &descLen) && desc && descLen > 1) {
                    std::wstring d(desc);
                    if (!d.empty() && d.size() < 48) return WideToUtf8(d);
                }
            }
        }
    }
    std::string s = WideToUtf8(fallbackStem);
    if (!s.empty()) s[0] = (char)std::toupper((unsigned char)s[0]);
    return s;
}

struct RunningEnumCtx {
    std::vector<std::wstring> exes;
};

BOOL CALLBACK EnumRunningAppsProc(HWND hwnd, LPARAM lParam) {
    if (hwnd == g_hwnd) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != nullptr && !(exStyle & WS_EX_APPWINDOW)) return TRUE;
    int cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) return TRUE;
    if (GetWindowTextLengthW(hwnd) == 0) return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return TRUE;
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return TRUE;
    wchar_t path[MAX_PATH]{};
    DWORD len = MAX_PATH;
    if (QueryFullProcessImageNameW(hProc, 0, path, &len) && len > 0) {
        auto* ctx = reinterpret_cast<RunningEnumCtx*>(lParam);
        ctx->exes.push_back(path);
    }
    CloseHandle(hProc);
    return TRUE;
}

std::string ScanLiveDockAppsJson() {
    std::vector<DockAppInfo> apps;
    std::map<std::string, size_t> byId;

    // 1. Always put File Explorer first (matching explorerFirst)
    {
        wchar_t winDir[MAX_PATH]{};
        GetWindowsDirectoryW(winDir, MAX_PATH);
        std::wstring expPath = std::wstring(winDir) + L"\\explorer.exe";
        DockAppInfo info;
        info.id = "explorer.exe";
        info.name = "Проводник";
        info.exePath = WideToUtf8(expPath);
        info.iconUrl = ExtractExeIconDataUrl(expPath);
        info.isPinned = true;
        info.isRunning = true;
        byId[info.id] = apps.size();
        apps.push_back(std::move(info));
    }

    // 2. Scan Taskbar Pinned shortcuts
    PWSTR appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData))) {
        std::wstring pinDir = std::wstring(appData) + L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar";
        CoTaskMemFree(appData);
        WIN32_FIND_DATAW fd{};
        HANDLE hFind = FindFirstFileW((pinDir + L"\\*.lnk").c_str(), &fd);
        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                std::wstring lnk = pinDir + L"\\" + fd.cFileName;
                std::wstring iconLoc;
                int iconIdx = 0;
                std::wstring target = ResolveShortcutTarget(lnk, iconLoc, iconIdx);
                if (target.empty()) continue;
                const wchar_t* fname = PathFindFileNameW(target.c_str());
                if (!fname || !*fname) continue;
                std::string id = ToLowerAscii(WideToUtf8(fname));
                if (id.size() < 4 || id.substr(id.size() - 4) != ".exe") continue;
                if (byId.count(id)) {
                    apps[byId[id]].isPinned = true;
                    continue;
                }
                std::wstring stem = fd.cFileName;
                if (stem.size() > 4) stem.resize(stem.size() - 4);
                DockAppInfo info;
                info.id = id;
                info.name = WideToUtf8(stem);
                info.exePath = WideToUtf8(target);
                info.iconUrl = ExtractExeIconDataUrl(target, iconLoc, iconIdx);
                info.isPinned = true;
                byId[id] = apps.size();
                apps.push_back(std::move(info));
            } while (FindNextFileW(hFind, &fd));
            FindClose(hFind);
        }
    }

    // 3. Scan running visible top-level windows
    RunningEnumCtx ctx;
    EnumWindows(EnumRunningAppsProc, reinterpret_cast<LPARAM>(&ctx));
    for (const auto& exeW : ctx.exes) {
        const wchar_t* fname = PathFindFileNameW(exeW.c_str());
        if (!fname || !*fname) continue;
        std::string id = ToLowerAscii(WideToUtf8(fname));
        if (id == "dock-settings.exe" || id == "applicationframehost.exe" || id == "textinputhost.exe" || id == "shellexperiencehost.exe") continue;
        auto it = byId.find(id);
        if (it != byId.end()) {
            apps[it->second].isRunning = true;
            continue;
        }
        std::wstring stem = fname;
        if (stem.size() > 4) stem.resize(stem.size() - 4);
        DockAppInfo info;
        info.id = id;
        info.name = CleanExeDisplayName(exeW, stem);
        info.exePath = WideToUtf8(exeW);
        info.iconUrl = ExtractExeIconDataUrl(exeW);
        info.isRunning = true;
        byId[id] = apps.size();
        apps.push_back(std::move(info));
    }

    std::ostringstream ss;
    ss << "{\"type\":\"dockApps\",\"apps\":[";
    for (size_t i = 0; i < apps.size(); ++i) {
        if (i) ss << ",";
        const auto& a = apps[i];
        ss << "{\"id\":\"" << JsonEscape(a.id) << "\","
           << "\"name\":\"" << JsonEscape(a.name) << "\","
           << "\"exePath\":\"" << JsonEscape(a.exePath) << "\","
           << "\"iconUrl\":\"" << JsonEscape(a.iconUrl) << "\","
           << "\"isPinned\":" << (a.isPinned ? "true" : "false") << ","
           << "\"isRunning\":" << (a.isRunning ? "true" : "false") << "}";
    }
    ss << "]}";
    return ss.str();
}

// ---------- Named Pipe IPC ----------

bool SendPipeCommand(const std::string& command, std::string& replyOut) {
    HANDLE pipe = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 2; ++attempt) {
        pipe = CreateFileW(kPipeName, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe != INVALID_HANDLE_VALUE) break;
        if (GetLastError() == ERROR_PIPE_BUSY) {
            WaitNamedPipeW(kPipeName, 300);
        } else {
            return false;
        }
    }
    if (pipe == INVALID_HANDLE_VALUE) return false;

    std::string payload = command + "\n";
    DWORD written = 0;
    bool ok = WriteFile(pipe, payload.data(), (DWORD)payload.size(), &written, nullptr) != FALSE;
    if (ok) {
        char buf[8192];
        DWORD read = 0;
        replyOut.clear();
        while (ReadFile(pipe, buf, sizeof(buf) - 1, &read, nullptr) && read > 0) {
            replyOut.append(buf, read);
            if (replyOut.find('\n') != std::string::npos) break;
        }
        while (!replyOut.empty() && (replyOut.back() == '\n' || replyOut.back() == '\r')) {
            replyOut.pop_back();
        }
    }
    CloseHandle(pipe);
    return ok && !replyOut.empty();
}

void PostJsonToWeb(const std::string& jsonUtf8) {
    if (!g_webview) return;
    std::wstring w = Utf8ToWide(jsonUtf8);
    g_webview->PostWebMessageAsJson(w.c_str());
}

// Minimal JSON string field extractor for trusted local WebView2 messages
std::string ExtractJsonStringField(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) ++pos;
    if (pos >= json.size() || json[pos] != '\"') return {};
    ++pos;
    std::string out;
    while (pos < json.size() && json[pos] != '\"') {
        if (json[pos] == '\\' && pos + 1 < json.size()) {
            char next = json[++pos];
            if (next == 'n') out.push_back('\n');
            else if (next == 'r') out.push_back('\r');
            else if (next == 't') out.push_back('\t');
            else out.push_back(next);
        } else {
            out.push_back(json[pos]);
        }
        ++pos;
    }
    return out;
}

std::string ExtractJsonSubObject(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();
    while (pos < json.size() && json[pos] == ' ') ++pos;
    if (pos >= json.size() || json[pos] != '{') return {};
    int depth = 0;
    bool inStr = false;
    size_t start = pos;
    for (size_t i = pos; i < json.size(); ++i) {
        char c = json[i];
        if (c == '\"' && (i == 0 || json[i - 1] != '\\')) inStr = !inStr;
        else if (!inStr) {
            if (c == '{') ++depth;
            else if (c == '}') {
                --depth;
                if (depth == 0) return json.substr(start, i - start + 1);
            }
        }
    }
    return {};
}

std::wstring SanitizeFileStem(const std::string& appId) {
    std::string out;
    for (char c : appId) {
        if (std::isalnum((unsigned char)c) || c == '-' || c == '_') out.push_back((char)std::tolower((unsigned char)c));
        else out.push_back('_');
    }
    if (out.empty()) out = "app";
    return Utf8ToWide(out);
}

void HandleBridgeMessage(const std::string& rawJson) {
    std::string type = ExtractJsonStringField(rawJson, "type");
    if (type == "windowControl") {
        std::string action = ExtractJsonStringField(rawJson, "action");
        if (action == "close") PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        else if (action == "minimize") ShowWindow(g_hwnd, SW_MINIMIZE);
        else if (action == "maximize") {
            WINDOWPLACEMENT wp{sizeof(wp)};
            GetWindowPlacement(g_hwnd, &wp);
            ShowWindow(g_hwnd, wp.showCmd == SW_MAXIMIZE ? SW_RESTORE : SW_MAXIMIZE);
        } else if (action == "drag") {
            ReleaseCapture();
            SendMessageW(g_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        }
        return;
    }

    if (type == "getSettings") {
        std::string reply;
        if (SendPipeCommand("GET", reply)) {
            PostJsonToWeb("{\"type\":\"settings\",\"connected\":true,\"data\":" + reply + "}");
        } else {
            std::string disk = ReadTextFile(GetConfigPath());
            if (disk.empty()) disk = "{}";
            PostJsonToWeb("{\"type\":\"settings\",\"connected\":false,\"data\":" + disk + "}");
        }
        return;
    }

    if (type == "patchSettings") {
        std::string data = ExtractJsonSubObject(rawJson, "data");
        if (data.empty()) return;
        std::string reply;
        bool live = SendPipeCommand("PATCH " + data, reply);
        if (!live) WriteTextFileAtomic(GetConfigPath(), data);
        PostJsonToWeb(std::string("{\"type\":\"synced\",\"connected\":") + (live ? "true" : "false") + "}");
        return;
    }

    if (type == "resetSettings") {
        std::string reply;
        bool live = SendPipeCommand("RESET", reply);
        DeleteFileW(GetConfigPath().c_str());
        std::string current = "{}";
        if (live) SendPipeCommand("GET", current);
        PostJsonToWeb("{\"type\":\"settings\",\"connected\":" + std::string(live ? "true" : "false") + ",\"data\":" + current + "}");
        return;
    }

    if (type == "reload") {
        std::string reply;
        bool live = SendPipeCommand("RELOAD", reply);
        PostJsonToWeb(std::string("{\"type\":\"synced\",\"connected\":") + (live ? "true" : "false") + "}");
        return;
    }

    if (type == "ping") {
        std::string reply;
        bool live = SendPipeCommand("PING", reply);
        PostJsonToWeb(std::string("{\"type\":\"pong\",\"connected\":") + (live ? "true" : "false") + "}");
        return;
    }

    if (type == "getDockApps") {
        PostJsonToWeb(ScanLiveDockAppsJson());
        return;
    }

    if (type == "getCustomIcons") {
        std::string disk = ReadTextFile(GetCustomIconsJsonPath());
        if (disk.empty()) disk = "{}";
        PostJsonToWeb("{\"type\":\"customIcons\",\"data\":" + disk + "}");
        return;
    }

    if (type == "pickIconFile") {
        std::string appId = ExtractJsonStringField(rawJson, "appId");
        wchar_t fileBuf[MAX_PATH]{};
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = g_hwnd;
        ofn.lpstrFilter = L"Иконки и изображения (*.png;*.ico;*.jpg;*.jpeg;*.bmp)\0*.png;*.ico;*.jpg;*.jpeg;*.bmp\0Все файлы (*.*)\0*.*\0";
        ofn.lpstrFile = fileBuf;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrTitle = L"Выберите иконку для приложения";
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetOpenFileNameW(&ofn)) {
            std::wstring chosen = fileBuf;
            std::string preview = FileToPngDataUrl(chosen);
            PostJsonToWeb("{\"type\":\"iconPicked\",\"appId\":\"" + JsonEscape(appId) +
                          "\",\"filePath\":\"" + JsonEscape(WideToUtf8(chosen)) +
                          "\",\"preview\":\"" + JsonEscape(preview) + "\"}");
        } else {
            PostJsonToWeb("{\"type\":\"iconPicked\",\"appId\":\"" + JsonEscape(appId) + "\",\"cancelled\":true}");
        }
        return;
    }

    if (type == "saveBakedIcon") {
        std::string appId = ExtractJsonStringField(rawJson, "appId");
        std::string pngB64 = ExtractJsonStringField(rawJson, "pngBase64");
        size_t comma = pngB64.find(',');
        if (comma != std::string::npos) pngB64 = pngB64.substr(comma + 1);
        auto bytes = Base64Decode(pngB64);
        std::wstring outPath = GetIconsDir() + L"\\" + SanitizeFileStem(appId) + L".png";
        bool ok = !bytes.empty() && WriteBinaryFileAtomic(outPath, bytes);
        PostJsonToWeb("{\"type\":\"bakedIconSaved\",\"appId\":\"" + JsonEscape(appId) +
                      "\",\"ok\":" + (ok ? "true" : "false") +
                      ",\"path\":\"" + JsonEscape(WideToUtf8(outPath)) + "\"}");
        return;
    }

    if (type == "saveCustomIcons") {
        std::string jsonBlob = ExtractJsonSubObject(rawJson, "data");
        std::string listBlob = ExtractJsonStringField(rawJson, "manifest");
        if (!jsonBlob.empty()) WriteTextFileAtomic(GetCustomIconsJsonPath(), jsonBlob);
        WriteTextFileAtomic(GetCustomIconsListPath(), listBlob);
        std::string reply;
        bool live = SendPipeCommand("RELOAD", reply);
        PostJsonToWeb(std::string("{\"type\":\"customIconsSaved\",\"connected\":") + (live ? "true" : "false") + "}");
        return;
    }

    if (type == "getPackStatus") {
        std::thread([]() {
            PostJsonFromAnyThread(BuildPackStatusJson());
        }).detach();
        return;
    }

    if (type == "getModSettings") {
        std::string modId = SanitizeModId(ExtractJsonStringField(rawJson, "id"));
        if (modId.empty()) return;
        std::thread([modId]() {
            std::wstring wId = Utf8ToWide(modId);
            std::string cliOut = RunWindhawkCliHidden(L"mod settings get \"" + wId + L"\" --json");
            bool ok = !cliOut.empty() && cliOut.find("\"success\":true") != std::string::npos;
            std::string msg = "{\"type\":\"modSettings\",\"id\":\"" + JsonEscape(modId) +
                              "\",\"ok\":" + (ok ? "true" : "false") +
                              ",\"payload\":" + (ok ? cliOut : "null") + "}";
            PostJsonFromAnyThread(std::move(msg));
        }).detach();
        return;
    }

    if (type == "saveModSettings") {
        std::string modId = SanitizeModId(ExtractJsonStringField(rawJson, "id"));
        std::string settingsObj = ExtractJsonSubObject(rawJson, "settings");
        if (modId.empty() || settingsObj.empty()) return;

        // Parse flat JSON object into vector of (key, valueStr) pairs safely
        std::vector<std::pair<std::string, std::string>> pairs;
        size_t i = 0;
        if (settingsObj[i] == '{') ++i;
        while (i < settingsObj.size()) {
            while (i < settingsObj.size() && (settingsObj[i] == ' ' || settingsObj[i] == '\t' || settingsObj[i] == '\r' || settingsObj[i] == '\n' || settingsObj[i] == ',')) ++i;
            if (i >= settingsObj.size() || settingsObj[i] == '}') break;
            if (settingsObj[i] != '"') break;
            ++i;
            std::string key;
            while (i < settingsObj.size() && settingsObj[i] != '"') {
                if (settingsObj[i] == '\\' && i + 1 < settingsObj.size()) key.push_back(settingsObj[++i]);
                else key.push_back(settingsObj[i]);
                ++i;
            }
            if (i < settingsObj.size()) ++i; // closing quote
            while (i < settingsObj.size() && (settingsObj[i] == ' ' || settingsObj[i] == '\t' || settingsObj[i] == ':')) ++i;
            if (i >= settingsObj.size()) break;
            std::string val;
            if (settingsObj[i] == '"') {
                ++i;
                while (i < settingsObj.size() && settingsObj[i] != '"') {
                    if (settingsObj[i] == '\\' && i + 1 < settingsObj.size()) {
                        char nx = settingsObj[++i];
                        if (nx == 'n') val.push_back('\n');
                        else if (nx == 'r') val.push_back('\r');
                        else if (nx == 't') val.push_back('\t');
                        else val.push_back(nx);
                    } else {
                        val.push_back(settingsObj[i]);
                    }
                    ++i;
                }
                if (i < settingsObj.size()) ++i;
            } else {
                while (i < settingsObj.size() && settingsObj[i] != ',' && settingsObj[i] != '}') {
                    char c = settingsObj[i++];
                    if (c != ' ' && c != '\t' && c != '\r' && c != '\n') val.push_back(c);
                }
                if (val == "true") val = "1";
                else if (val == "false") val = "0";
            }
            if (!key.empty()) pairs.emplace_back(std::move(key), std::move(val));
        }

        if (pairs.empty()) return;

        auto psQuote = [](const std::string& s) {
            std::string out = "'";
            for (char c : s) {
                if (c == '\'') out += "''";
                else if (c == '\r' || c == '\n') continue;
                else out.push_back(c);
            }
            out += "'";
            return out;
        };

        std::ostringstream ss;
        ss << "$cli = 'C:\\Program Files\\Windhawk\\windhawk-cli.exe'\r\n";
        ss << "$argsList = @('mod','settings','set'," << psQuote(modId);
        for (const auto& kv : pairs) {
            ss << "," << psQuote(kv.first + "=" + kv.second);
        }
        ss << ",'--yes','--quiet')\r\n";
        ss << "& $cli @argsList\r\n";
        std::string psScript = ss.str();

        std::thread([psScript, modId]() {
            wchar_t tempDir[MAX_PATH]{};
            GetTempPathW(MAX_PATH, tempDir);
            wchar_t scriptPath[MAX_PATH]{};
            swprintf_s(scriptPath, L"%smacos-dock-settings-%lu.ps1", tempDir, (unsigned long)GetTickCount64());
            std::string fullScript = "$ErrorActionPreference = 'Continue'\r\n" + psScript + "\r\n";
            WriteTextFileAtomic(scriptPath, fullScript);

            std::wstring params = L"-NoProfile -ExecutionPolicy Bypass -File \"" + std::wstring(scriptPath) + L"\"";
            SHELLEXECUTEINFOW sei{};
            sei.cbSize = sizeof(sei);
            sei.fMask = SEE_MASK_NOCLOSEPROCESS;
            sei.hwnd = g_hwnd;
            sei.lpVerb = L"runas";
            sei.lpFile = L"powershell.exe";
            sei.lpParameters = params.c_str();
            sei.nShow = SW_HIDE;

            bool launched = ShellExecuteExW(&sei) != FALSE;
            DWORD exitCode = 1;
            if (launched && sei.hProcess) {
                WaitForSingleObject(sei.hProcess, 60000);
                GetExitCodeProcess(sei.hProcess, &exitCode);
                CloseHandle(sei.hProcess);
            }
            DeleteFileW(scriptPath);

            PostJsonFromAnyThread(std::string("{\"type\":\"modSettingsSaved\",\"id\":\"") + JsonEscape(modId) +
                                  "\",\"ok\":" + ((launched && exitCode == 0) ? "true" : "false") +
                                  ",\"cancelled\":" + (!launched ? "true" : "false") + "}");

            std::wstring wId = Utf8ToWide(modId);
            std::string cliOut = RunWindhawkCliHidden(L"mod settings get \"" + wId + L"\" --json");
            bool ok = !cliOut.empty() && cliOut.find("\"success\":true") != std::string::npos;
            PostJsonFromAnyThread("{\"type\":\"modSettings\",\"id\":\"" + JsonEscape(modId) +
                                  "\",\"ok\":" + (ok ? "true" : "false") +
                                  ",\"payload\":" + (ok ? cliOut : "null") + "}");
        }).detach();
        return;
    }

    if (type == "togglePackMod") {
        std::string modId = SanitizeModId(ExtractJsonStringField(rawJson, "id"));
        std::string action = ExtractJsonStringField(rawJson, "action"); // "enable" | "disable"
        if (modId.empty() || (action != "enable" && action != "disable")) return;
        std::string script = "$cli = 'C:\\Program Files\\Windhawk\\windhawk-cli.exe'\r\n";
        script += "& $cli mod " + action + " '" + modId + "' --yes --quiet\r\n";
        RunElevatedScriptAndRefresh(script, action + ":" + modId);
        return;
    }

    if (type == "installModPack") {
        auto enableIds = ExtractJsonStringArray(rawJson, "enableIds");
        auto disableIds = ExtractJsonStringArray(rawJson, "disableIds");
        auto installIds = ExtractJsonStringArray(rawJson, "installIds");
        std::ostringstream ss;
        ss << "$cli = 'C:\\Program Files\\Windhawk\\windhawk-cli.exe'\r\n";
        for (const auto& rawId : installIds) {
            std::string id = SanitizeModId(rawId);
            if (!id.empty()) ss << "& $cli mod install '" << id << "' --yes --quiet\r\n";
        }
        for (const auto& rawId : disableIds) {
            std::string id = SanitizeModId(rawId);
            if (!id.empty()) ss << "& $cli mod disable '" << id << "' --yes --quiet\r\n";
        }
        for (const auto& rawId : enableIds) {
            std::string id = SanitizeModId(rawId);
            if (!id.empty()) ss << "& $cli mod enable '" << id << "' --yes --quiet\r\n";
        }
        // Apply preset conflict-safe setting for windows-animations if present
        bool hasWa = false;
        for (const auto& id : enableIds) if (id == "windows-animations") hasWa = true;
        for (const auto& id : installIds) if (id == "windows-animations") hasWa = true;
        if (hasWa) {
            ss << "$wa = 'HKLM:\\SOFTWARE\\Windhawk\\Engine\\Mods\\windows-animations\\Settings'\r\n";
            ss << "if (Test-Path $wa) { Set-ItemProperty -Path $wa -Name 'close.close_animation' -Value 0 -Type DWord -ErrorAction SilentlyContinue }\r\n";
        }
        RunElevatedScriptAndRefresh(ss.str(), "installPack");
        return;
    }
}

void ResizeWebView() {
    if (!g_controller || !g_hwnd) return;
    RECT rc{};
    GetClientRect(g_hwnd, &rc);
    g_controller->put_Bounds(rc);
}

void InitWebView2() {
    std::wstring userData = GetWebViewUserDataDir();
    CreateCoreWebView2EnvironmentWithOptions(
        nullptr, userData.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [](HRESULT envHr, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(envHr) || !env) return envHr;
                return env->CreateCoreWebView2Controller(
                    g_hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [](HRESULT ctrlHr, ICoreWebView2Controller* ctrl) -> HRESULT {
                            if (FAILED(ctrlHr) || !ctrl) return ctrlHr;
                            g_controller = ctrl;
                            g_controller->get_CoreWebView2(&g_webview);
                            ComPtr<ICoreWebView2Controller2> ctrl2;
                            if (SUCCEEDED(g_controller.As(&ctrl2))) {
                                COREWEBVIEW2_COLOR bg{255, 10, 10, 10};
                                ctrl2->put_DefaultBackgroundColor(bg);
                            }
                            ComPtr<ICoreWebView2Settings> settings;
                            if (SUCCEEDED(g_webview->get_Settings(&settings))) {
                                settings->put_AreDefaultContextMenusEnabled(FALSE);
                                settings->put_IsStatusBarEnabled(FALSE);
                                settings->put_IsZoomControlEnabled(FALSE);
                                settings->put_AreDevToolsEnabled(TRUE);
                            }
                            ResizeWebView();
                            g_webview->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR msg = nullptr;
                                        if (SUCCEEDED(args->get_WebMessageAsJson(&msg)) && msg) {
                                            std::string utf8 = WideToUtf8(msg);
                                            CoTaskMemFree(msg);
                                            HandleBridgeMessage(utf8);
                                        }
                                        return S_OK;
                                    }).Get(),
                                nullptr);

                            std::string html = LoadEmbeddedHtml();
                            if (!html.empty()) {
                                std::wstring whtml = Utf8ToWide(html);
                                g_webview->NavigateToString(whtml.c_str());
                            }
                            return S_OK;
                        }).Get());
            }).Get());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_NCCALCSIZE:
            if (wParam == TRUE) return 0;
            break;
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = kMinW;
            mmi->ptMinTrackSize.y = kMinH;
            return 0;
        }
        case WM_NCHITTEST: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            RECT rc{};
            GetWindowRect(hwnd, &rc);
            constexpr int kBorder = 6;
            bool left = pt.x < rc.left + kBorder;
            bool right = pt.x >= rc.right - kBorder;
            bool top = pt.y < rc.top + kBorder;
            bool bottom = pt.y >= rc.bottom - kBorder;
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
        case WM_SIZE:
            ResizeWebView();
            return 0;
        case WM_PACK_MSG_READY: {
            auto* payload = reinterpret_cast<std::string*>(lParam);
            if (payload) {
                PostJsonToWeb(*payload);
                delete payload;
            }
            return 0;
        }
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

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(kWindowClass, nullptr);
        if (existing) {
            if (IsIconic(existing)) ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput gdipIn;
    Gdiplus::GdiplusStartup(&g_gdipToken, &gdipIn, nullptr);

    HICON hIconBig = static_cast<HICON>(LoadImageW(
        hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 256, 256, LR_DEFAULTCOLOR));
    HICON hIconSmall = static_cast<HICON>(LoadImageW(
        hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));

    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = kWindowClass;
    wc.hIcon = hIconBig ? hIconBig : LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = hIconSmall ? hIconSmall : wc.hIcon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(10, 10, 10));
    RegisterClassExW(&wc);

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int x = (screenW - kDefaultW) / 2;
    int y = (screenH - kDefaultH) / 2;

    g_hwnd = CreateWindowExW(
        0, kWindowClass, L"WinStudio",
        WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU,
        x, y, kDefaultW, kDefaultH,
        nullptr, nullptr, hInst, nullptr);

    if (g_hwnd) {
        if (wc.hIcon) SendMessageW(g_hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(wc.hIcon));
        if (wc.hIconSm) SendMessageW(g_hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(wc.hIconSm));
        BOOL dark = TRUE;
        DwmSetWindowAttribute(g_hwnd, 20, &dark, sizeof(dark));
        int cornerPref = 2;  // DWMWCP_ROUND
        DwmSetWindowAttribute(g_hwnd, 33, &cornerPref, sizeof(cornerPref));
        COLORREF borderCol = RGB(38, 38, 38);
        DwmSetWindowAttribute(g_hwnd, 34, &borderCol, sizeof(borderCol));

        ShowWindow(g_hwnd, nCmdShow);
        UpdateWindow(g_hwnd);
        InitWebView2();

        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (g_gdipToken) Gdiplus::GdiplusShutdown(g_gdipToken);
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}
