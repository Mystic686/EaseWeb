#include <windows.h>
#include <windowsx.h>

#include <wrl.h>
#include "WebView2.h"
#include <string>
#include <vector>
#include <commctrl.h>
#include <fstream>
#include <sstream>
#include <ctime>
#include <algorithm>

#include <mmsystem.h>
#include <winhttp.h>

#include <thread>
#include <atomic>
#include <queue>
#include <mutex>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "winhttp.lib")

using namespace Microsoft::WRL;

// Data structures
struct HistoryEntry {
    std::wstring url;
    std::wstring title;
    std::time_t timestamp;
};

struct Bookmark {
    std::wstring url;
    std::wstring title;
};

struct SpeedDial {
    std::wstring url;
    std::wstring title;
};

// Global variables
HINSTANCE g_hInstance;
HWND g_hWnd;
HWND g_hUrlBar;
HWND g_hGoButton;
HWND g_hHomeButton;
HWND g_hHistoryButton;
HWND g_hBookmarkButton;
HWND g_hBackButton;
HWND g_hForwardButton;
HWND g_hSuggestionList;
ComPtr<ICoreWebView2Controller> g_webviewController;
ComPtr<ICoreWebView2> g_webview;
int g_windowWidth = 1200;
int g_windowHeight = 800;

// Tabs
struct BrowserTab {
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> webview;
    std::wstring title;
    std::wstring url;
};
std::vector<BrowserTab> g_tabs;
int g_activeTab = -1;
ComPtr<ICoreWebView2Environment> g_webviewEnv;

// Data storage
std::vector<HistoryEntry> g_history;
std::vector<Bookmark> g_bookmarks;
std::vector<SpeedDial> g_speedDials;
std::wstring g_currentUrl;
bool g_isOnLandingPage = false;

// Accessibility: TTS and STT (Whisper.cpp + WASAPI)
#include <mmdeviceapi.h>
#include <audioclient.h>
#include "whisper.h"

// Profiles and Environment
std::wstring g_currentProfile = L"Default";
std::wstring GetProfilePath(const std::wstring& profileName);

// AI Cloud API Keys (Groq for blazing fast Llama 3)
std::wstring g_groqApiKey = L""; // Empty string reverts browser to the original rules-based offline system

struct whisper_context; // Forward declare for whisper.cpp
whisper_context* g_whisper_ctx = nullptr;

bool g_ttsEnabled = true;
bool g_voiceCommandActive = false;
std::atomic<bool> g_speechInProgress(false);
std::atomic<bool> g_isRecording(false);
std::atomic<bool> g_continuousListening(false);
std::vector<float> g_audioBuffer;
std::thread g_audioThread;
HWND g_hTTSButton;
HWND g_hVoiceButton;

// Hotkey for Universal Command Bar (Ctrl + K)
HWND g_hUniversalCommandBar;
bool g_isCommandBarVisible = false;

// Dark theme colors
const COLORREF DARK_BG = RGB(25, 25, 28);
const COLORREF DARK_CONTROL_BG = RGB(40, 40, 45);
const COLORREF DARK_TEXT = RGB(230, 230, 230);
const COLORREF DARK_BORDER = RGB(60, 60, 65);
const COLORREF ACCENT_COLOR = RGB(88, 166, 255);
const COLORREF BUTTON_BG = RGB(55, 55, 60);
const COLORREF BUTTON_HOVER = RGB(70, 70, 75);

// Brushes for dark theme
HBRUSH g_hBrushDarkBg = NULL;
HBRUSH g_hBrushControlBg = NULL;
HBRUSH g_hBrushButtonBg = NULL;
HFONT g_hFont = NULL;

// Autocomplete suggestions
std::vector<std::wstring> g_suggestions = {
    L"https://www.google.com",
    L"https://www.github.com",
    L"https://www.youtube.com",
    L"https://www.wikipedia.org",
    L"https://www.reddit.com",
    L"https://www.twitter.com",
    L"https://www.stackoverflow.com",
    L"https://www.amazon.com",
    L"https://www.netflix.com"
};

// Forward declarations
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK UrlBarProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
LRESULT CALLBACK CommandBarProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
void InitializeWebView();
void NavigateToUrl(const std::wstring& url);
void ShowSuggestions(const std::wstring& text);
void HideSuggestions();
void LoadHistory();
void SaveHistory();
void AddToHistory(const std::wstring& url, const std::wstring& title);
void LoadBookmarks();
void SaveBookmarks();
void AddBookmark(const std::wstring& url, const std::wstring& title);
void LoadSpeedDials();
void SaveSpeedDials();
void ShowLandingPage();
void ShowHistoryDialog();
void ShowBookmarksDialog();
std::wstring GenerateLandingPageHTML();
std::wstring GetDataPath(const std::wstring& filename);
void ResizeControls(int width, int height);

// TTS and STT functions
void InitializeSpeech();
void CleanupSpeech();
void ProcessWhisperAudio();
void ProcessVoiceCommand(const std::wstring& command);
void ExecuteAIAssistantAction(const std::wstring& actionJson);
void Speak(const std::wstring& text, bool interrupt = false);
void SpeakAsync(const std::wstring& text);
void StopSpeaking();
void ReadCurrentPage();
void ReadPageTitle();
void ReadURLBar();
void ToggleTTS();
void StartVoiceCommand();
void StopVoiceCommand();
void ProcessVoiceCommand(const std::wstring& command);
void ReadHelp();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    g_hInstance = hInstance;

    // Initialize COM for Speech API
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    // Load persistent data
    LoadHistory();
    LoadBookmarks();
    LoadSpeedDials();

    // Create dark theme brushes
    g_hBrushDarkBg = CreateSolidBrush(DARK_BG);
    g_hBrushControlBg = CreateSolidBrush(DARK_CONTROL_BG);
    g_hBrushButtonBg = CreateSolidBrush(BUTTON_BG);

    // Create modern font
    g_hFont = CreateFontW(
        16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"
    );

    // Initialize common controls
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

    // Register window class
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"SimpleBrowserClass";
    // Turn off normal background erasing so WM_PAINT handles everything cleanly
    // wc.hbrBackground = g_hBrushDarkBg;
    wc.hbrBackground = NULL; 
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    // Create main window
    g_hWnd = CreateWindowExW(
        0,
        L"SimpleBrowserClass",
        L"Easeweb",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (g_hWnd == NULL)
    {
        return 0;
    }

    // Create Back button
    g_hBackButton = CreateWindowW(
        L"BUTTON",
        L"\u25C0",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        10, 10, 45, 35,
        g_hWnd,
        (HMENU)4,
        hInstance,
        NULL
    );

    // Create Forward button
    g_hForwardButton = CreateWindowW(
        L"BUTTON",
        L"\u25B6",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        60, 10, 45, 35,
        g_hWnd,
        (HMENU)5,
        hInstance,
        NULL
    );

    // Create Reload button
    g_hHomeButton = CreateWindowW(
        L"BUTTON",
        L"\u21BB",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        110, 10, 45, 35,
        g_hWnd,
        (HMENU)6,
        hInstance,
        NULL
    );

    // Create URL bar
    g_hUrlBar = CreateWindowExW(
        0,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        165, 10, 850, 35,
        g_hWnd,
        (HMENU)1,
        hInstance,
        NULL
    );
    SendMessage(g_hUrlBar, WM_SETFONT, (WPARAM)g_hFont, TRUE);

    // Subclass the URL bar for autocomplete
    SetWindowSubclass(g_hUrlBar, UrlBarProc, 0, 0);

    // Create suggestion listbox (initially hidden)
    g_hSuggestionList = CreateWindowExW(
        0,
        L"LISTBOX",
        NULL,
        WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL,
        165, 47, 850, 180,
        g_hWnd,
        (HMENU)3,
        hInstance,
        NULL
    );
    SendMessage(g_hSuggestionList, WM_SETFONT, (WPARAM)g_hFont, TRUE);

    // Create Go button
    g_hGoButton = CreateWindowW(
        L"BUTTON",
        L"\u2192",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        1020, 10, 45, 35,
        g_hWnd,
        (HMENU)2,
        hInstance,
        NULL
    );

    // Create Bookmark button
    g_hBookmarkButton = CreateWindowW(
        L"BUTTON",
        L"\u2605",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        1070, 10, 45, 35,
        g_hWnd,
        (HMENU)7,
        hInstance,
        NULL
    );

    // Create History button
    g_hHistoryButton = CreateWindowW(
        L"BUTTON",
        L"\u2630",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        1120, 10, 45, 35,
        g_hWnd,
        (HMENU)8,
        hInstance,
        NULL
    );

    // Create TTS Toggle button
    g_hTTSButton = CreateWindowW(
        L"BUTTON",
        L"\U0001F50A", // Speaker icon
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        10, 50, 45, 35,
        g_hWnd,
        (HMENU)9,
        hInstance,
        NULL
    );

    // Create Voice Command button
    g_hVoiceButton = CreateWindowW(
        L"BUTTON",
        L"\U0001F3A4", // Microphone icon
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        60, 50, 45, 35,
        g_hWnd,
        (HMENU)10,
        hInstance,
        NULL
    );

    // Create Universal Command Bar (Spotlight Style) - Initially hidden
    g_hUniversalCommandBar = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, // Keep it floating on top
        L"EDIT",
        L"",
        WS_CHILD | WS_BORDER | ES_CENTER | ES_AUTOHSCROLL,
        (1200 / 2) - 250, 150, 500, 40, // Centered width 500, Height 40
        g_hWnd,
        (HMENU)11, // New ID
        hInstance,
        NULL
    );
    SendMessage(g_hUniversalCommandBar, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    SetWindowSubclass(g_hUniversalCommandBar, CommandBarProc, 0, 0);

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // Get initial window size
    RECT rect;
    GetClientRect(g_hWnd, &rect);
    g_windowWidth = rect.right;
    g_windowHeight = rect.bottom;

    // Initialize WebView2
    InitializeWebView();

    // Initialize Speech API
    InitializeSpeech();

    // Announce startup
    if (g_ttsEnabled) {
        Speak(L"Easeweb browser ready. Press Control H for help.");
    }

    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Cleanup
    CleanupSpeech();
    DeleteObject(g_hBrushDarkBg);
    DeleteObject(g_hBrushControlBg);
    DeleteObject(g_hBrushButtonBg);
    DeleteObject(g_hFont);

    CoUninitialize();

    return 0;
}



void CreateNewBrowserTab(std::wstring initialUrl = L"")
{
    if (!g_webviewEnv) return;

    g_webviewEnv->CreateCoreWebView2Controller(g_hWnd,
        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [initialUrl](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                if (controller != nullptr) {
                    ComPtr<ICoreWebView2> webview;
                    controller->get_CoreWebView2(&webview);
                    
                    BrowserTab newTab;
                    newTab.controller = controller;
                    newTab.webview = webview;
                    newTab.title = initialUrl.empty() ? L"New Tab" : L"Loading...";
                    newTab.url = initialUrl;
                    
                    g_tabs.push_back(newTab);
                    
                    // Hide current active tab
                    if (g_activeTab >= 0 && g_activeTab < (int)g_tabs.size() - 1) {
                         g_tabs[g_activeTab].controller->put_IsVisible(FALSE);
                    }
                    
                    g_activeTab = (int)g_tabs.size() - 1;
                    g_webviewController = controller;
                    g_webview = webview;

                    // 1. Core Performance & Efficiency Tweaks
                    ICoreWebView2Settings* settings;
                    if (SUCCEEDED(g_webview->get_Settings(&settings))) {
                        ICoreWebView2Settings6* settings6;
                        if (SUCCEEDED(settings->QueryInterface(IID_PPV_ARGS(&settings6)))) {
                            settings6->put_IsSwipeNavigationEnabled(TRUE);
                            settings6->Release();
                        }
                        settings->Release();
                    }

                    // Set dark theme for WebView2
                    ICoreWebView2_13* webview13;
                    if (SUCCEEDED(g_webview->QueryInterface(IID_PPV_ARGS(&webview13)))) {
                        ICoreWebView2Profile* profile;
                        if (SUCCEEDED(webview13->get_Profile(&profile))) {
                            profile->put_PreferredColorScheme(COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK);
                            profile->Release();
                        }
                        webview13->Release();
                    }

                    // 2. Native Ad & Tracker Blocking (Custom Sandbox Web Resource Filter)
                    g_webview->AddWebResourceRequestedFilter(L"*://*doubleclick.net/*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
                    g_webview->AddWebResourceRequestedFilter(L"*://*google-analytics.com/*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
                    g_webview->AddWebResourceRequestedFilter(L"*://*tracker*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_IMAGE);
                    g_webview->add_WebResourceRequested(
                        Callback<ICoreWebView2WebResourceRequestedEventHandler>(
                            [](ICoreWebView2* sender, ICoreWebView2WebResourceRequestedEventArgs* args) -> HRESULT {
                                ComPtr<ICoreWebView2WebResourceResponse> response;
                                g_webviewEnv->CreateWebResourceResponse(nullptr, 403, L"Forbidden", L"", &response);
                                args->put_Response(response.Get());
                                return S_OK;
                            }
                        ).Get(), nullptr);

                    // Add navigation event handler
                    g_webview->add_NavigationCompleted(
                        Callback<ICoreWebView2NavigationCompletedEventHandler>(
                            [](ICoreWebView2* webview, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                LPWSTR uri;
                                webview->get_Source(&uri);
                                if (uri) {
                                    g_currentUrl = uri;
                                    if (g_currentUrl.find(L"about:blank") == std::wstring::npos &&
                                        g_currentUrl.find(L"data:text/html") == std::wstring::npos) {
                                        SetWindowTextW(g_hUrlBar, uri);

                                        // Get page title and add to history
                                        LPWSTR title;
                                        webview->get_DocumentTitle(&title);
                                        if (title) {
                                            AddToHistory(uri, title);
                                            // Update tab title
                                            for(auto& t : g_tabs) {
                                                if (t.webview.Get() == webview) {
                                                    t.title = title;
                                                    break;
                                                }
                                            }
                                            InvalidateRect(g_hWnd, nullptr, FALSE);
                                            CoTaskMemFree(title);
                                        }
                                    }
                                    CoTaskMemFree(uri);
                                }
                                return S_OK;
                            }).Get(), nullptr);

                    // Add Title Changed event handler
                    g_webview->add_DocumentTitleChanged(
                        Callback<ICoreWebView2DocumentTitleChangedEventHandler>(
                            [](ICoreWebView2* sender, IUnknown* args) -> HRESULT {
                                LPWSTR title;
                                sender->get_DocumentTitle(&title);
                                if (title) {
                                    for(auto& t : g_tabs) {
                                        if (t.webview.Get() == sender) {
                                            t.title = title;
                                            break;
                                        }
                                    }
                                    CoTaskMemFree(title);
                                    InvalidateRect(g_hWnd, nullptr, FALSE);
                                }
                                return S_OK;
                            }).Get(), nullptr);

                    RECT bounds;
                    GetClientRect(g_hWnd, &bounds);
                    bounds.left = 260; // Start after sidebar
                    bounds.top = 60; // Start below top toolbar
                    bounds.bottom = bounds.bottom - 40; // End before status bar
                    g_webviewController->put_Bounds(bounds);

                    if (!initialUrl.empty()) {
                         NavigateToUrl(initialUrl);
                    } else {
                         ShowLandingPage();
                    }
                }
                return S_OK;
            }).Get());
}

void SwitchToTab(int index) {
    if (index >= 0 && index < (int)g_tabs.size()) {
        if (g_activeTab >= 0 && g_activeTab < (int)g_tabs.size()) {
            g_tabs[g_activeTab].controller->put_IsVisible(FALSE);
        }
        g_activeTab = index;
        g_webviewController = g_tabs[index].controller;
        g_webview = g_tabs[index].webview;
        
        g_webviewController->put_IsVisible(TRUE);
        
        LPWSTR uri;
        if (SUCCEEDED(g_webview->get_Source(&uri)) && uri) {
            SetWindowTextW(g_hUrlBar, uri);
            CoTaskMemFree(uri);
        }
        InvalidateRect(g_hWnd, nullptr, FALSE);
    }
}

void InitializeWebView()
{
    // Define the profile directory for Workspaces/Profiles
    std::wstring userDataFolder = GetProfilePath(g_currentProfile);

    CreateCoreWebView2EnvironmentWithOptions(nullptr, userDataFolder.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                g_webviewEnv = env;
                CreateNewBrowserTab(L"");
                return S_OK;
            }).Get());
}


void NavigateToUrl(const std::wstring& url)
{
    if (g_webview)
    {
        g_isOnLandingPage = false;
        std::wstring fullUrl = url;
        if (fullUrl.find(L"http://") != 0 && fullUrl.find(L"https://") != 0)
        {
            fullUrl = L"https://" + fullUrl;
        }
        g_webview->Navigate(fullUrl.c_str());
    }
}

void ShowSuggestions(const std::wstring& text)
{
    SendMessage(g_hSuggestionList, LB_RESETCONTENT, 0, 0);
    
    if (text.empty())
    {
        ShowWindow(g_hSuggestionList, SW_HIDE);
        return;
    }

    int count = 0;
    for (const auto& suggestion : g_suggestions)
    {
        if (suggestion.find(text) != std::wstring::npos)
        {
            SendMessageW(g_hSuggestionList, LB_ADDSTRING, 0, (LPARAM)suggestion.c_str());
            count++;
        }
    }

    if (count > 0)
    {
        ShowWindow(g_hSuggestionList, SW_SHOW);
    }
    else
    {
        ShowWindow(g_hSuggestionList, SW_HIDE);
    }
}

void HideSuggestions()
{
    ShowWindow(g_hSuggestionList, SW_HIDE);
}

LRESULT CALLBACK UrlBarProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
    switch (uMsg)
    {
    case WM_CHAR:
        if (wParam == VK_RETURN)
        {
            wchar_t url[1024];
            GetWindowTextW(hwnd, url, 1024);
            NavigateToUrl(url);
            HideSuggestions();
            return 0;
        }
        break;

    case WM_KEYDOWN:
        if (wParam == VK_DOWN)
        {
            if (IsWindowVisible(g_hSuggestionList))
            {
                SetFocus(g_hSuggestionList);
                SendMessage(g_hSuggestionList, LB_SETCURSEL, 0, 0);
                return 0;
            }
        }
        else if (wParam == VK_ESCAPE)
        {
            HideSuggestions();
            return 0;
        }
        break;

    case WM_KILLFOCUS:
        if ((HWND)wParam != g_hSuggestionList)
        {
            PostMessage(g_hWnd, WM_USER + 1, 0, 0);
        }
        break;
    }

    LRESULT result = DefSubclassProc(hwnd, uMsg, wParam, lParam);

    if (uMsg == WM_CHAR && wParam != VK_RETURN)
    {
        wchar_t text[1024];
        GetWindowTextW(hwnd, text, 1024);
        ShowSuggestions(text);
    }

    return result;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_KEYDOWN:
        if (GetKeyState(VK_CONTROL) & 0x8000) {
            switch (wParam) {
            case 'R': // Ctrl+R: Read current page
                ReadCurrentPage();
                return 0;
            case 'T': // Ctrl+T: Toggle TTS
                ToggleTTS();
                return 0;
            case 'Q': // Ctrl+Q: Stop reading (Quiet)
                StopSpeaking();
                return 0;
            case 'U': // Ctrl+U: Read URL
                ReadURLBar();
                return 0;
            case 'H': // Ctrl+H: Read help
                ReadHelp();
                return 0;
            case 'K': // Ctrl+K: Universal Command Bar / Spotlight
                if (g_isCommandBarVisible) {
                    ShowWindow(g_hUniversalCommandBar, SW_HIDE);
                    SetFocus(g_hUrlBar);
                } else {
                    ShowWindow(g_hUniversalCommandBar, SW_SHOW);
                    SetWindowTextW(g_hUniversalCommandBar, L""); // Clear text
                    SetFocus(g_hUniversalCommandBar);
                }
                g_isCommandBarVisible = !g_isCommandBarVisible;
                return 0;
            case 'V': // Ctrl+V: Voice command (if Shift is also pressed)
                if (GetKeyState(VK_SHIFT) & 0x8000) {
                    if (g_voiceCommandActive) {
                        StopVoiceCommand();
                    } else {
                        StartVoiceCommand();
                    }
                    return 0;
                }
                break;
            }
        }
        break;

    case WM_DRAWITEM:
        {
            LPDRAWITEMSTRUCT pDIS = (LPDRAWITEMSTRUCT)lParam;
            if (pDIS->CtlType == ODT_BUTTON)
            {
                // Get button text
                wchar_t text[32];
                GetWindowTextW(pDIS->hwndItem, text, 32);

                // Set colors based on state
                COLORREF bgColor = BUTTON_BG;
                COLORREF textColor = DARK_TEXT;
                
                if (pDIS->itemState & ODS_SELECTED) {
                    bgColor = RGB(80, 80, 90);
                } else if (pDIS->itemState & ODS_FOCUS || pDIS->itemState & ODS_HOTLIGHT) {
                    bgColor = BUTTON_HOVER;
                }

                // Create rounded rectangle
                HBRUSH hBrush = CreateSolidBrush(bgColor);
                HPEN hPen = CreatePen(PS_SOLID, 1, DARK_BORDER);
                SelectObject(pDIS->hDC, hBrush);
                SelectObject(pDIS->hDC, hPen);
                
                RoundRect(pDIS->hDC, pDIS->rcItem.left, pDIS->rcItem.top, 
                         pDIS->rcItem.right, pDIS->rcItem.bottom, 8, 8);

                // Draw text
                SetTextColor(pDIS->hDC, textColor);
                SetBkMode(pDIS->hDC, TRANSPARENT);
                SelectObject(pDIS->hDC, g_hFont);
                DrawTextW(pDIS->hDC, text, -1, &pDIS->rcItem, 
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                DeleteObject(hBrush);
                DeleteObject(hPen);
                return TRUE;
            }
        }
        break;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, DARK_TEXT);
            SetBkColor(hdc, DARK_CONTROL_BG);
            return (LRESULT)g_hBrushControlBg;
        }

    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, DARK_TEXT);
            SetBkColor(hdc, DARK_BG);
            return (LRESULT)g_hBrushDarkBg;
        }

    case WM_SIZE:
        {
            g_windowWidth = LOWORD(lParam);
            g_windowHeight = HIWORD(lParam);
            ResizeControls(g_windowWidth, g_windowHeight);
            
            if (g_webviewController != nullptr)
            {
                RECT bounds;
                bounds.left = 260; // Start after sidebar
                bounds.top = 60; // Start below top toolbar
                bounds.right = g_windowWidth;
                bounds.bottom = g_windowHeight - 40; // End before status bar
                g_webviewController->put_Bounds(bounds);
            }
            
            // Force redraw of our custom sidebar/status bar areas
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
    {
        int xPos = GET_X_LPARAM(lParam); 
        int yPos = GET_Y_LPARAM(lParam); 
        
        // Check if inside sidebar
        if (xPos >= 20 && xPos <= 240) {
            int tabY = 50;
            for (size_t i = 0; i < g_tabs.size(); i++) {
                if (yPos >= tabY && yPos <= tabY + 40) {
                    SwitchToTab(i);
                    return 0;
                }
                tabY += 45;
            }
            if (yPos >= tabY && yPos <= tabY + 40) {
                CreateNewBrowserTab(L"");
                return 0;
            }
        }
        return 0;
    }
    
    case WM_ERASEBKGND:
        return 1; // Handled in WM_PAINT

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            // 1. Draw Left Sidebar (Tabs & Profiles)
            RECT sidebarRect = {0, 0, 260, g_windowHeight};
            HBRUSH hSidebarBrush = CreateSolidBrush(RGB(20, 20, 23)); // Darker sidebar
            FillRect(hdc, &sidebarRect, hSidebarBrush);
            DeleteObject(hSidebarBrush);

            // 2. Draw Top Toolbar Background
            RECT topBarRect = {260, 0, g_windowWidth, 60};
            HBRUSH hTopBarBrush = CreateSolidBrush(RGB(25, 25, 28)); // Main Dark BG
            FillRect(hdc, &topBarRect, hTopBarBrush);

            // 3. Draw Bottom Status Bar
            RECT statusBarRect = {260, g_windowHeight - 40, g_windowWidth, g_windowHeight};
            FillRect(hdc, &statusBarRect, hSidebarBrush); // Match sidebar hue
            
            // Draw subtle separator lines
            HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(45, 45, 50));
            SelectObject(hdc, hBorderPen);
            MoveToEx(hdc, 260, 0, NULL);
            LineTo(hdc, 260, g_windowHeight); // Vertical sidebar separator
            MoveToEx(hdc, 260, g_windowHeight - 40, NULL);
            LineTo(hdc, g_windowWidth, g_windowHeight - 40); // Horizontal statusbar separator
            DeleteObject(hBorderPen);

            // 4. Draw Typography (Mocking up the tabs and status text)
            SetBkMode(hdc, TRANSPARENT);
            SelectObject(hdc, g_hFont);

            // Left Sidebar Text
            SetTextColor(hdc, RGB(230, 230, 230));
            RECT titleRect = {20, 15, 240, 45};
            DrawTextW(hdc, L"Tabs", -1, &titleRect, DT_SINGLELINE | DT_VCENTER);

            // Draw Tabs
            int tabY = 50;
            HBRUSH hDarkHighlight = CreateSolidBrush(RGB(40, 45, 55));
            HBRUSH hHover = CreateSolidBrush(RGB(30, 35, 40));

            for (size_t i = 0; i < g_tabs.size(); i++) {
                RECT tabRect = {20, tabY, 240, tabY + 40};
                if (i == (size_t)g_activeTab) FillRect(hdc, &tabRect, hDarkHighlight);
                else g_tabs[i].webview ? FillRect(hdc, &tabRect, hHover) : 0;

                SetTextColor(hdc, RGB(200, 200, 255));
                RECT textRect = {35, tabY, 240, tabY + 40};
                std::wstring title = g_tabs[i].title;
                if (title.length() > 25) title = title.substr(0, 22) + L"...";
                DrawTextW(hdc, title.c_str(), -1, &textRect, DT_SINGLELINE | DT_VCENTER);

                tabY += 45;
            }

            // Draw New Tab Button
            RECT newTabRect = {20, tabY, 240, tabY + 40};
            FillRect(hdc, &newTabRect, hHover);
            SetTextColor(hdc, RGB(180, 255, 180));
            RECT newTabText = {35, tabY, 240, tabY + 40};
            DrawTextW(hdc, L"+   New Tab", -1, &newTabText, DT_SINGLELINE | DT_VCENTER);

            DeleteObject(hDarkHighlight);
            DeleteObject(hHover);

            // Left Sidebar Bottom Profiling
            SetTextColor(hdc, RGB(120, 120, 130));
            RECT sleepRect = {20, g_windowHeight - 35, 240, g_windowHeight};
            DrawTextW(hdc, L"Memory saved          0 tabs sleeping", -1, &sleepRect, DT_SINGLELINE | DT_VCENTER);

            // Bottom Status Bar Elements
            SetTextColor(hdc, RGB(150, 150, 150));
            RECT statusText = {280, g_windowHeight - 35, 500, g_windowHeight};
            DrawTextW(hdc, L"Ready    \u2022 TTS Active", -1, &statusText, DT_SINGLELINE | DT_VCENTER);

            // Shield status info
            SetTextColor(hdc, RGB(50, 200, 100)); // Green color
            RECT shieldText = {450, g_windowHeight - 35, 600, g_windowHeight};
            DrawTextW(hdc, L"\u2022 Shield: Active", -1, &shieldText, DT_SINGLELINE | DT_VCENTER);

            EndPaint(hwnd, &ps);
            DeleteObject(hTopBarBrush);
        }
        return 0;

    case WM_USER + 1: // Delayed hide suggestions
        HideSuggestions();
        return 0;
        
    case WM_USER + 2: // Voice command processing result
    {
        std::wstring* pText = (std::wstring*)lParam;
        if (pText) {
            ProcessVoiceCommand(*pText);
            delete pText;
        }
        return 0;
    }

    case WM_USER + 3: // AI processed action
    {
        std::wstring* pJson = (std::wstring*)lParam;
        if (pJson) {
            ExecuteAIAssistantAction(*pJson);
            delete pJson;
        }
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == 2) // Go button clicked
        {
            wchar_t url[1024];
            GetWindowTextW(g_hUrlBar, url, 1024);
            NavigateToUrl(url);
            HideSuggestions();
        }
        else if (LOWORD(wParam) == 4) // Back button
        {
            if (g_webview) {
                g_webview->GoBack();
            }
        }
        else if (LOWORD(wParam) == 5) // Forward button
        {
            if (g_webview) {
                g_webview->GoForward();
            }
        }
        else if (LOWORD(wParam) == 6) // Home button
        {
            ShowLandingPage();
        }
        else if (LOWORD(wParam) == 7) // Bookmark button
        {
            if (!g_currentUrl.empty() && g_currentUrl.find(L"data:text/html") == std::wstring::npos) {
                LPWSTR title;
                if (g_webview && SUCCEEDED(g_webview->get_DocumentTitle(&title))) {
                    AddBookmark(g_currentUrl, title ? title : L"Untitled");
                    MessageBoxW(g_hWnd, L"Bookmark added!", L"Success", MB_OK | MB_ICONINFORMATION);
                    if (title) CoTaskMemFree(title);
                }
            }
        }
        else if (LOWORD(wParam) == 8) // History button
        {
            ShowHistoryDialog();
        }
        else if (LOWORD(wParam) == 9) // TTS Toggle button
        {
            ToggleTTS();
        }
        else if (LOWORD(wParam) == 10) // Voice Command button
        {
            if (g_voiceCommandActive) {
                StopVoiceCommand();
            } else {
                StartVoiceCommand();
            }
        }
        else if (LOWORD(wParam) == 3 && HIWORD(wParam) == LBN_SELCHANGE) // Suggestion selected
        {
            int index = (int)SendMessage(g_hSuggestionList, LB_GETCURSEL, 0, 0);
            if (index != LB_ERR)
            {
                wchar_t text[1024];
                SendMessageW(g_hSuggestionList, LB_GETTEXT, index, (LPARAM)text);
                SetWindowTextW(g_hUrlBar, text);
                SetFocus(g_hUrlBar);
                SendMessage(g_hUrlBar, EM_SETSEL, 0, -1);
            }
        }
        else if (LOWORD(wParam) == 3 && HIWORD(wParam) == LBN_DBLCLK) // Suggestion double-clicked
        {
            int index = (int)SendMessage(g_hSuggestionList, LB_GETCURSEL, 0, 0);
            if (index != LB_ERR)
            {
                wchar_t text[1024];
                SendMessageW(g_hSuggestionList, LB_GETTEXT, index, (LPARAM)text);
                SetWindowTextW(g_hUrlBar, text);
                NavigateToUrl(text);
                HideSuggestions();
                SetFocus(g_hUrlBar);
            }
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// Helper function to get data file path
std::wstring GetDataPath(const std::wstring& filename)
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring exePath(path);
    size_t pos = exePath.find_last_of(L"\\/");
    return exePath.substr(0, pos + 1) + g_currentProfile + L"_" + filename;
}

LRESULT CALLBACK CommandBarProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
    switch (uMsg)
    {
    case WM_CHAR:
        if (wParam == VK_RETURN)
        {
            wchar_t query[1024];
            GetWindowTextW(hwnd, query, 1024);
            std::wstring q(query);
            
            // basic command routing 
            if (q == L"/settings" || q == L"/s") {
                MessageBoxW(g_hWnd, L"Settings panel coming soon!", L"Universal Command", MB_OK);
            } 
            else if (q == L"/history" || q == L"/h") {
                ShowHistoryDialog();
            } 
            else if (q == L"/bookmarks" || q == L"/b") {
                ShowBookmarksDialog();
            } 
            else if (q == L"/help" || q == L"/info") {
                ReadHelp();
            }
            else if (q == L"/home" || q == L"/new") {
                ShowLandingPage();
            }
            else if (q == L"/tts" || q == L"/voice") {
                ToggleTTS();
            }
            else if (q == L"/reload" || q == L"/r") {
                if (g_webview) g_webview->Reload();
            }
            else if (q == L"/back") {
                if (g_webview) g_webview->GoBack();
            }
            else if (q == L"/forward") {
                if (g_webview) g_webview->GoForward();
            }
            else {
                // Default to standard search/navigate logic if it's not a command
                if (q.find(L"http") != 0 && q.find(L".") == std::wstring::npos) {
                    std::wstring searchUrl = L"https://www.google.com/search?q=" + q;
                    std::replace(searchUrl.begin() + 32, searchUrl.end(), L' ', L'+');
                    NavigateToUrl(searchUrl);
                } else {
                    NavigateToUrl(q);
                }
            }
            // Hide the bar after execution
            ShowWindow(hwnd, SW_HIDE);
            g_isCommandBarVisible = false;
            SetFocus(g_hWnd); // return focus
            return 0;
        }
        else if (wParam == VK_ESCAPE)
        {
            ShowWindow(hwnd, SW_HIDE);
            g_isCommandBarVisible = false;
            SetFocus(g_hWnd);
            return 0;
        }
        break;
    case WM_KILLFOCUS:
        ShowWindow(hwnd, SW_HIDE);
        g_isCommandBarVisible = false;
        break;
    }
    return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

std::wstring GetProfilePath(const std::wstring& profileName)
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring exePath(path);
    size_t pos = exePath.find_last_of(L"\\/");
    return exePath.substr(0, pos + 1) + L"ProfileData_" + profileName;
}

// History management
void LoadHistory()
{
    std::wifstream file(GetDataPath(L"history.txt"));
    if (file.is_open())
    {
        std::wstring line;
        while (std::getline(file, line))
        {
            size_t pos1 = line.find(L'|');
            size_t pos2 = line.find(L'|', pos1 + 1);
            if (pos1 != std::wstring::npos && pos2 != std::wstring::npos)
            {
                HistoryEntry entry;
                entry.url = line.substr(0, pos1);
                entry.title = line.substr(pos1 + 1, pos2 - pos1 - 1);
                entry.timestamp = std::stoll(line.substr(pos2 + 1));
                g_history.push_back(entry);
            }
        }
        file.close();
    }
}

void SaveHistory()
{
    std::wofstream file(GetDataPath(L"history.txt"));
    if (file.is_open())
    {
        // Keep only last 100 entries
        size_t start = g_history.size() > 100 ? g_history.size() - 100 : 0;
        for (size_t i = start; i < g_history.size(); i++)
        {
            file << g_history[i].url << L"|" << g_history[i].title << L"|" 
                 << g_history[i].timestamp << L"\n";
        }
        file.close();
    }
}

void AddToHistory(const std::wstring& url, const std::wstring& title)
{
    // Don't add duplicates from last entry
    if (!g_history.empty() && g_history.back().url == url)
        return;
    
    HistoryEntry entry;
    entry.url = url;
    entry.title = title;
    entry.timestamp = std::time(nullptr);
    g_history.push_back(entry);
    SaveHistory();
}

// Bookmarks management
void LoadBookmarks()
{
    std::wifstream file(GetDataPath(L"bookmarks.txt"));
    if (file.is_open())
    {
        std::wstring line;
        while (std::getline(file, line))
        {
            size_t pos = line.find(L'|');
            if (pos != std::wstring::npos)
            {
                Bookmark bookmark;
                bookmark.url = line.substr(0, pos);
                bookmark.title = line.substr(pos + 1);
                g_bookmarks.push_back(bookmark);
            }
        }
        file.close();
    }
}

void SaveBookmarks()
{
    std::wofstream file(GetDataPath(L"bookmarks.txt"));
    if (file.is_open())
    {
        for (const auto& bookmark : g_bookmarks)
        {
            file << bookmark.url << L"|" << bookmark.title << L"\n";
        }
        file.close();
    }
}

void AddBookmark(const std::wstring& url, const std::wstring& title)
{
    // Check if already bookmarked
    for (const auto& bookmark : g_bookmarks)
    {
        if (bookmark.url == url)
            return;
    }
    
    Bookmark bookmark;
    bookmark.url = url;
    bookmark.title = title;
    g_bookmarks.push_back(bookmark);
    SaveBookmarks();
}

// Speed Dial management
void LoadSpeedDials()
{
    std::wifstream file(GetDataPath(L"speeddial.txt"));
    if (file.is_open())
    {
        std::wstring line;
        while (std::getline(file, line))
        {
            size_t pos = line.find(L'|');
            if (pos != std::wstring::npos)
            {
                SpeedDial dial;
                dial.url = line.substr(0, pos);
                dial.title = line.substr(pos + 1);
                g_speedDials.push_back(dial);
            }
        }
        file.close();
    }
    
    // Add default speed dials if empty
    if (g_speedDials.empty())
    {
        g_speedDials.push_back({L"https://www.google.com", L"Google"});
        g_speedDials.push_back({L"https://www.github.com", L"GitHub"});
        g_speedDials.push_back({L"https://www.youtube.com", L"YouTube"});
        g_speedDials.push_back({L"https://www.wikipedia.org", L"Wikipedia"});
        SaveSpeedDials();
    }
}

void SaveSpeedDials()
{
    std::wofstream file(GetDataPath(L"speeddial.txt"));
    if (file.is_open())
    {
        for (const auto& dial : g_speedDials)
        {
            file << dial.url << L"|" << dial.title << L"\n";
        }
        file.close();
    }
}

// Generate landing page HTML
std::wstring GenerateLandingPageHTML()
{
    std::wstringstream html;
    html << L"<!DOCTYPE html><html><head><meta charset='utf-8'>";
    html << L"<style>";
    html << L"* { margin: 0; padding: 0; box-sizing: border-box; }";
    html << L"body { background: linear-gradient(135deg, #1a1a1e 0%, #2d1b3d 50%, #1a1a2e 100%); color: #e8e8e8; font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; overflow-x: hidden; min-height: 100vh; padding: 40px 20px; position: relative; }";
    html << L"body::before { content: ''; position: absolute; top: 0; left: 0; right: 0; bottom: 0; background: radial-gradient(circle at 20% 80%, rgba(102, 126, 234, 0.15) 0%, transparent 50%), radial-gradient(circle at 80% 20%, rgba(118, 75, 162, 0.15) 0%, transparent 50%); pointer-events: none; }";
    html << L"h1 { text-align: center; font-size: 2.8em; font-weight: 300; margin-bottom: 50px; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); -webkit-background-clip: text; -webkit-text-fill-color: transparent; background-clip: text; letter-spacing: 1px; position: relative; z-index: 1; text-shadow: 0 0 30px rgba(102, 126, 234, 0.3); }";
    html << L".container { max-width: 1400px; margin: 0 auto; position: relative; z-index: 1; }";
    html << L".section { margin-bottom: 60px; animation: fadeInUp 0.6s ease-out; }";
    html << L".section h2 { color: #7c8bff; font-size: 1.5em; font-weight: 400; margin-bottom: 25px; padding-bottom: 12px; border-bottom: 2px solid rgba(124, 139, 255, 0.3); display: flex; align-items: center; gap: 10px; }";
    html << L".section-icon { font-size: 1.3em; }";
    html << L".speed-dial-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(170px, 1fr)); gap: 24px; }";
    html << L".speed-dial-item { background: linear-gradient(145deg, rgba(65, 65, 85, 0.7) 0%, rgba(45, 45, 65, 0.7) 100%); backdrop-filter: blur(12px); padding: 32px 22px; border-radius: 18px; text-align: center; cursor: pointer; transition: all 0.4s cubic-bezier(0.4, 0, 0.2, 1); text-decoration: none; color: #e8e8e8; display: flex; flex-direction: column; align-items: center; justify-content: center; border: 1px solid rgba(124, 139, 255, 0.15); position: relative; overflow: hidden; box-shadow: 0 4px 12px rgba(0, 0, 0, 0.3); }";
    html << L".speed-dial-item::before { content: ''; position: absolute; top: 0; left: 0; right: 0; bottom: 0; background: linear-gradient(135deg, rgba(102, 126, 234, 0.15) 0%, rgba(118, 75, 162, 0.15) 100%); opacity: 0; transition: opacity 0.4s ease; border-radius: 18px; }";
    html << L".speed-dial-item:hover { transform: translateY(-10px) scale(1.03); box-shadow: 0 24px 48px rgba(102, 126, 234, 0.4), 0 0 0 1px rgba(124, 139, 255, 0.5); border-color: rgba(124, 139, 255, 0.5); }";
    html << L".speed-dial-item:hover::before { opacity: 1; }";
    html << L".speed-dial-icon { font-size: 64px; margin-bottom: 16px; filter: drop-shadow(0 6px 12px rgba(0,0,0,0.4)); position: relative; z-index: 1; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); -webkit-background-clip: text; -webkit-text-fill-color: transparent; background-clip: text; }";
    html << L".speed-dial-favicon { width: 64px; height: 64px; margin-bottom: 16px; border-radius: 12px; object-fit: cover; filter: drop-shadow(0 6px 12px rgba(0,0,0,0.4)); position: relative; z-index: 1; background: rgba(255,255,255,0.05); }";
    html << L".speed-dial-title { font-weight: 500; font-size: 1em; letter-spacing: 0.4px; position: relative; z-index: 1; }";
    html << L".add-new { background: linear-gradient(145deg, rgba(102, 126, 234, 0.25) 0%, rgba(118, 75, 162, 0.25) 100%); border: 2px dashed rgba(124, 139, 255, 0.5); }";
    html << L".add-new:hover { background: linear-gradient(145deg, rgba(102, 126, 234, 0.35) 0%, rgba(118, 75, 162, 0.35) 100%); border-color: rgba(124, 139, 255, 0.7); box-shadow: 0 24px 48px rgba(118, 75, 162, 0.3); }";
    html << L".bookmark-list, .history-list { list-style: none; display: grid; gap: 14px; }";
    html << L".bookmark-item, .history-item { background: linear-gradient(145deg, rgba(65, 65, 85, 0.5) 0%, rgba(45, 45, 65, 0.5) 100%); backdrop-filter: blur(12px); padding: 20px 24px; border-radius: 14px; display: flex; align-items: center; transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1); border: 1px solid rgba(124, 139, 255, 0.15); box-shadow: 0 2px 8px rgba(0, 0, 0, 0.2); }";
    html << L".bookmark-item:hover, .history-item:hover { background: linear-gradient(145deg, rgba(75, 75, 95, 0.6) 0%, rgba(55, 55, 75, 0.6) 100%); transform: translateX(10px); border-color: rgba(124, 139, 255, 0.4); box-shadow: 0 6px 16px rgba(102, 126, 234, 0.3); }";
    html << L".bookmark-link, .history-link { color: #aabbff; text-decoration: none; flex: 1; font-size: 0.98em; transition: color 0.2s ease; }";
    html << L".bookmark-link:hover, .history-link:hover { color: #ddeeff; }";
    html << L".empty-state { text-align: center; padding: 70px 30px; color: #999; font-size: 1em; background: rgba(40, 40, 55, 0.4); border-radius: 16px; border: 2px dashed rgba(124, 139, 255, 0.25); backdrop-filter: blur(8px); }";
    html << L"@keyframes fadeInUp { from { opacity: 0; transform: translateY(40px); } to { opacity: 1; transform: translateY(0); } }";
    html << L"</style></head><body>";
    
    html << L"<div class='container'>";
    html << L"<h1>&#10024; Welcome to Easeweb &#10024;</h1>";
    
    // Speed Dial section
    html << L"<div class='section'>";
    html << L"<h2><span class='section-icon'>&#128640;</span>Speed Dial</h2>";
    html << L"<div class='speed-dial-grid'>";
    for (const auto& dial : g_speedDials)
    {
        html << L"<a href='" << dial.url << L"' class='speed-dial-item'>";
        // Extract domain for favicon
        std::wstring domain = dial.url;
        size_t start = domain.find(L"://");
        if (start != std::wstring::npos) {
            domain = domain.substr(start + 3);
            size_t end = domain.find(L"/");
            if (end != std::wstring::npos) domain = domain.substr(0, end);
        }
        html << L"<img src='https://www.google.com/s2/favicons?domain=" << domain << L"&sz=64' class='speed-dial-favicon' onerror='this.style.display=\"none\"; this.nextElementSibling.style.display=\"block\"'>";
        html << L"<div class='speed-dial-icon' style='display:none;'>&#127760;</div>";
        html << L"<div class='speed-dial-title'>" << dial.title << L"</div>";
        html << L"</a>";
    }
    html << L"<div class='speed-dial-item add-new' onclick='addSpeedDial()'>";
    html << L"<div class='speed-dial-icon'>&#10133;</div>";
    html << L"<div class='speed-dial-title'>Add New</div>";
    html << L"</div>";
    html << L"</div></div>";
    
    // Bookmarks section
    html << L"<div class='section'>";
    html << L"<h2><span class='section-icon'>&#11088;</span>Bookmarks</h2>";
    if (g_bookmarks.empty())
    {
        html << L"<div class='empty-state'>No bookmarks yet. Click the star button to bookmark your favorite pages!</div>";
    }
    else
    {
        html << L"<ul class='bookmark-list'>";
        for (size_t i = g_bookmarks.size(); i > 0 && i > g_bookmarks.size() - 10; i--)
        {
            const auto& bookmark = g_bookmarks[i - 1];
            html << L"<li class='bookmark-item'>";
            html << L"<a href='" << bookmark.url << L"' class='bookmark-link'>&#128279; " << bookmark.title << L"</a>";
            html << L"</li>";
        }
        html << L"</ul>";
    }
    html << L"</div>";
    
    // Recent History section
    html << L"<div class='section'>";
    html << L"<h2><span class='section-icon'>&#128220;</span>Recent History</h2>";
    if (g_history.empty())
    {
        html << L"<div class='empty-state'>No browsing history yet. Start exploring the web!</div>";
    }
    else
    {
        html << L"<ul class='history-list'>";
        for (size_t i = g_history.size(); i > 0 && i > g_history.size() - 10; i--)
        {
            const auto& entry = g_history[i - 1];
            html << L"<li class='history-item'>";
            html << L"<a href='" << entry.url << L"' class='history-link'>&#128712; " << entry.title << L"</a>";
            html << L"</li>";
        }
        html << L"</ul>";
    }
    html << L"</div>";
    
    html << L"</div>";
    
    // JavaScript for adding speed dial
    html << L"<script>";
    html << L"function addSpeedDial() {";
    html << L"  var url = prompt('Enter URL:');";
    html << L"  if (url) {";
    html << L"    var title = prompt('Enter Title:');";
    html << L"    if (title) {";
    html << L"      window.chrome.webview.postMessage({action: 'addSpeedDial', url: url, title: title});";
    html << L"    }";
    html << L"  }";
    html << L"}";
    html << L"</script>";
    
    html << L"</body></html>";
    
    return html.str();
}

void ShowLandingPage()
{
    if (g_webview)
    {
        g_isOnLandingPage = true;
        std::wstring html = GenerateLandingPageHTML();
        g_webview->NavigateToString(html.c_str());
        SetWindowTextW(g_hUrlBar, L"");
        
        // Add message handler for speed dial additions
        g_webview->add_WebMessageReceived(
            Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                [](ICoreWebView2* sender, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                    LPWSTR message;
                    args->get_WebMessageAsJson(&message);
                    
                    std::wstring msg(message);
                    if (msg.find(L"addSpeedDial") != std::wstring::npos)
                    {
                        // Parse JSON-like message
                        size_t urlPos = msg.find(L"\"url\":\"");
                        size_t titlePos = msg.find(L"\"title\":\"");
                        if (urlPos != std::wstring::npos && titlePos != std::wstring::npos)
                        {
                            urlPos += 7;
                            titlePos += 9;
                            size_t urlEnd = msg.find(L"\"", urlPos);
                            size_t titleEnd = msg.find(L"\"", titlePos);
                            
                            if (urlEnd != std::wstring::npos && titleEnd != std::wstring::npos)
                            {
                                SpeedDial dial;
                                dial.url = msg.substr(urlPos, urlEnd - urlPos);
                                dial.title = msg.substr(titlePos, titleEnd - titlePos);
                                g_speedDials.push_back(dial);
                                SaveSpeedDials();
                                
                                // Refresh landing page
                                ShowLandingPage();
                            }
                        }
                    }
                    
                    CoTaskMemFree(message);
                    return S_OK;
                }).Get(), nullptr);
    }
}

std::wstring GenerateHistoryHTML()
{
    std::wstringstream html;
    html << L"<!DOCTYPE html><html><head><meta charset='utf-8'>";
    html << L"<style>";
    html << L"* { margin: 0; padding: 0; box-sizing: border-box; }";
    html << L"body { background-color: #202023; color: #e8e8e8; font-family: 'Segoe UI', system-ui, sans-serif; padding: 40px; display: flex; justify-content: center; }";
    html << L".modal { background: #252528; border-radius: 12px; width: 100%; max-width: 800px; padding: 24px; box-shadow: 0 8px 32px rgba(0,0,0,0.5); border: 1px solid #303035; }";
    html << L".header { display: flex; margin-bottom: 20px; align-items: center; justify-content: space-between; font-size: 1.2em; font-weight: 500; }";
    html << L".search-bar { background: #1a1a1c; border: 1px solid #35353a; padding: 12px; border-radius: 8px; width: 100%; font-size: 1em; color: white; margin-bottom: 24px; }";
    html << L".history-list { display: flex; flex-direction: column; gap: 10px; max-height: 60vh; overflow-y: auto; }";
    html << L".item { background: #2a2a2d; padding: 16px; border-radius: 8px; display: flex; flex-direction: column; text-decoration: none; color: inherit; transition: background 0.2s; border: 1px solid transparent; }";
    html << L".item:hover { background: #323236; border-color: #404045; }";
    html << L".title { font-weight: 500; font-size: 1.05em; margin-bottom: 4px; }";
    html << L".url { color: #888; font-size: 0.85em; }";
    html << L"</style></head><body>";
    
    html << L"<div class='modal'>";
    html << L"<div class='header'><span>&#128338; Browsing History</span></div>";
    html << L"<input class='search-bar' type='text' placeholder='Search history...'>";
    html << L"<div class='history-list'>";
    
    // Sort and render history items
    if (g_history.empty()) {
        html << L"<div style='text-align:center; padding: 40px; color:#666;'>No history found.</div>";
    } else {
        for (size_t i = g_history.size(); i > 0; i--) {
            const auto& entry = g_history[i - 1];
            html << L"<a href='" << entry.url << L"' class='item'>";
            html << L"<div class='title'>" << entry.title << L"</div>";
            html << L"<div class='url'>" << entry.url << L"</div>";
            html << L"</a>";
        }
    }
    
    html << L"</div></div></body></html>";
    return html.str();
}

void ShowHistoryDialog()
{
    if (g_webview) {
        std::wstring html = GenerateHistoryHTML();
        g_webview->NavigateToString(html.c_str());
    }
}
void ResizeControls(int width, int height)
{
    // Match the sleek UI design proportions
    int sidebarWidth = 260; // Dark grey left sidebar
    int topBarHeight = 60;  // Tool bar height
    int statusBarHeight = 40; // Bottom status bar height
    
    int urlBarWidth = width - sidebarWidth - 450; 
    if (urlBarWidth < 200) urlBarWidth = 200;
    
    // Begin placing controls after sidebar
    int currentX = sidebarWidth + 20;
    int btnY = 12;
    int btnSize = 36;
    
    SetWindowPos(g_hBackButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    SetWindowPos(g_hForwardButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    SetWindowPos(g_hHomeButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 15;
    
    // Omnibox
    SetWindowPos(g_hUrlBar, NULL, currentX, btnY + 2, urlBarWidth, btnSize - 4, SWP_NOZORDER);
    SetWindowPos(g_hSuggestionList, NULL, currentX, btnY + btnSize, urlBarWidth, 180, SWP_NOZORDER);
    currentX += urlBarWidth + 15;
    
    // Essential Tools
    SetWindowPos(g_hGoButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    SetWindowPos(g_hBookmarkButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    SetWindowPos(g_hHistoryButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    
    // Accessibility Tools mapped to the right
    SetWindowPos(g_hTTSButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    currentX += btnSize + 5;
    SetWindowPos(g_hVoiceButton, NULL, currentX, btnY, btnSize, btnSize, SWP_NOZORDER);
    
    // Recenter the universal search bar when window resizes
    if (g_hUniversalCommandBar != NULL) {
        SetWindowPos(g_hUniversalCommandBar, NULL, 
            sidebarWidth + ((width - sidebarWidth) / 2) - 250, 
            (height / 3) - 50, // Floating higher up
            500, 40, SWP_NOZORDER);
    }
}
std::wstring GenerateBookmarksHTML()
{
    std::wstringstream html;
    html << L"<!DOCTYPE html><html><head><meta charset='utf-8'>";
    html << L"<style>";
    html << L"* { margin: 0; padding: 0; box-sizing: border-box; }";
    html << L"body { background-color: #202023; color: #e8e8e8; font-family: 'Segoe UI', system-ui, sans-serif; padding: 40px; display: flex; justify-content: center; }";
    html << L".modal { background: #252528; border-radius: 12px; width: 100%; max-width: 800px; padding: 24px; box-shadow: 0 8px 32px rgba(0,0,0,0.5); border: 1px solid #303035; }";
    html << L".header { display: flex; margin-bottom: 20px; align-items: center; justify-content: space-between; font-size: 1.2em; font-weight: 500; }";
    html << L".search-bar { background: #1a1a1c; border: 1px solid #35353a; padding: 12px; border-radius: 8px; width: 100%; font-size: 1em; color: white; margin-bottom: 24px; }";
    html << L".bookmark-list { display: grid; grid-template-columns: 1fr; gap: 10px; max-height: 60vh; overflow-y: auto; }";
    html << L".item { background: #2a2a2d; padding: 16px; border-radius: 8px; display: flex; align-items: center; text-decoration: none; color: inherit; transition: background 0.2s; border: 1px solid transparent; gap: 16px; }";
    html << L".item:hover { background: #323236; border-color: #404045; }";
    html << L".icon { font-size: 24px; padding: 12px; background: #202023; border-radius: 8px; }";
    html << L".content { display: flex; flex-direction: column; }";
    html << L".title { font-weight: 500; font-size: 1.05em; margin-bottom: 4px; }";
    html << L".url { color: #888; font-size: 0.85em; }";
    html << L"</style></head><body>";
    
    html << L"<div class='modal'>";
    html << L"<div class='header'><span>&#11088; Bookmarks</span></div>";
    html << L"<input class='search-bar' type='text' placeholder='Search bookmarks...'>";
    html << L"<div class='bookmark-list'>";
    
    if (g_bookmarks.empty()) {
        html << L"<div style='text-align:center; padding: 40px; color:#666;'>No bookmarks saved.</div>";
    } else {
        for (const auto& bookmark : g_bookmarks) {
            html << L"<a href='" << bookmark.url << L"' class='item'>";
            html << L"<div class='icon'>&#127760;</div>";
            html << L"<div class='content'>";
            html << L"<div class='title'>" << bookmark.title << L"</div>";
            html << L"<div class='url'>" << bookmark.url << L"</div>";
            html << L"</div></a>";
        }
    }
    
    html << L"</div></div></body></html>";
    return html.str();
}

void ShowBookmarksDialog()
{
    if (g_webview) {
        std::wstring html = GenerateBookmarksHTML();
        g_webview->NavigateToString(html.c_str());
    }
}

// ==================== TTS AND STT IMPLEMENTATION ====================

void InitializeSpeech()
{
    // Initialize Whisper (STT)
    whisper_context_params cparams = whisper_context_default_params();
    g_whisper_ctx = whisper_init_from_file_with_params("whisper.cpp/models/ggml-base.en.bin", cparams);
    if (!g_whisper_ctx) {
        MessageBoxW(g_hWnd, L"Failed to load whisper model.", L"Warning", MB_OK | MB_ICONWARNING);
    } else {
        // Start continuous background listening
        g_continuousListening = true;
        g_audioThread = std::thread(ProcessWhisperAudio);
    }
}

void CleanupSpeech()
{
    StopSpeaking();
    
    g_continuousListening = false;
    if (g_audioThread.joinable()) {
        g_audioThread.join();
    }
    
    if (g_whisper_ctx) {
        whisper_free(g_whisper_ctx);
        g_whisper_ctx = nullptr;
    }
}

// TTS Queue system to remove delays
std::mutex g_ttsMutex;
std::queue<std::wstring> g_ttsQueue;
std::atomic<bool> g_ttsWorkerActive(false);

void TTSWorker() {
    while (g_speechInProgress) {
        std::wstring text;
        {
            std::lock_guard<std::mutex> lock(g_ttsMutex);
            if (g_ttsQueue.empty()) {
                g_speechInProgress = false;
                g_ttsWorkerActive = false;
                break;
            }
            text = g_ttsQueue.front();
            g_ttsQueue.pop();
        }

        int size_needed = WideCharToMultiByte(CP_UTF8, 0, &text[0], (int)text.size(), NULL, 0, NULL, NULL);
        std::string utf8_text(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, &text[0], (int)text.size(), &utf8_text[0], size_needed, NULL, NULL);

        std::ofstream out("tts_input.txt");
        if (out.is_open()) {
            out << utf8_text;
            out.close();

            std::wstring cmd = L"cmd.exe /c \"type tts_input.txt | .\\piper\\piper.exe -m .\\piper\\en_US-lessac-medium.onnx -f tts_output.wav -q\"";
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            ZeroMemory(&si, sizeof(si));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            ZeroMemory(&pi, sizeof(pi));

            if (CreateProcessW(NULL, &cmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, INFINITE);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);

                if (g_ttsEnabled && g_speechInProgress) {
                    // Play synchronously so the thread waits until audio finishes before synthesizing the next sentence
                    PlaySoundW(L"tts_output.wav", NULL, SND_FILENAME | SND_SYNC);
                }
            }
        }
    }
    g_ttsWorkerActive = false;
}

void Speak(const std::wstring& text, bool interrupt)
{
    if (!g_ttsEnabled || text.empty()) return;
    
    if (interrupt) {
        StopSpeaking();
    }
    
    g_speechInProgress = true;
    
    std::lock_guard<std::mutex> lock(g_ttsMutex);
    
    // Split the large text blob into sentences (roughly by punctuation) to destroy TTFB (Time to first byte) delay
    std::wstring currentSentence = L"";
    for (wchar_t c : text) {
        currentSentence += c;
        if (c == L'.' || c == L'!' || c == L'?' || c == L'\n') {
            if (currentSentence.length() > 2) g_ttsQueue.push(currentSentence);
            currentSentence.clear();
        }
    }
    if (currentSentence.length() > 2) g_ttsQueue.push(currentSentence);
    
    if (!g_ttsWorkerActive) {
        g_ttsWorkerActive = true;
        std::thread(TTSWorker).detach();
    }
}

void SpeakAsync(const std::wstring& text)
{
    Speak(text, false);
}

void StopSpeaking()
{
    g_speechInProgress = false;
    
    {
        std::lock_guard<std::mutex> lock(g_ttsMutex);
        while (!g_ttsQueue.empty()) g_ttsQueue.pop();
    }
    
    PlaySoundW(NULL, 0, 0); // Force-stops synchronous playing audio instantly
}

void ReadCurrentPage()
{
    if (!g_webview || !g_ttsEnabled) return;
    
    // Get page title
    LPWSTR title;
    if (SUCCEEDED(g_webview->get_DocumentTitle(&title)) && title) {
        std::wstring announcement = L"Current page: " + std::wstring(title);
        Speak(announcement, true);
        CoTaskMemFree(title);
    }
    
    // Get page content via ExecuteScript - clean up whitespace and quotes directly in JS
    std::wstring script = L"(function() { "
        L"var text = document.body.innerText || document.body.textContent || ''; "
        L"text = text.replace(/\\s+/g, ' '); " // Replace all newlines and tabs with spaces
        L"text = text.replace(/\"/g, ''); "    // Strip quotes to avoid JSON syntax reading
        L"return text.substring(0, 500); "     // Limit to first 500 chars 
        L"})();";
    
    g_webview->ExecuteScript(script.c_str(),
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [](HRESULT error, LPCWSTR result) -> HRESULT {
                if (SUCCEEDED(error) && result) {
                    std::wstring content(result);
                    // Remove quotes from JSON string
                    if (content.length() > 2 && content.front() == L'"' && content.back() == L'"') {
                        content = content.substr(1, content.length() - 2);
                    }
                    if (!content.empty()) {
                        SpeakAsync(content);
                    }
                }
                return S_OK;
            }).Get());
}

void ReadPageTitle()
{
    if (!g_webview || !g_ttsEnabled) return;
    
    LPWSTR title;
    if (SUCCEEDED(g_webview->get_DocumentTitle(&title)) && title) {
        Speak(std::wstring(title), true);
        CoTaskMemFree(title);
    }
}

void ReadURLBar()
{
    if (!g_ttsEnabled) return;
    
    wchar_t url[1024];
    GetWindowTextW(g_hUrlBar, url, 1024);
    
    if (wcslen(url) > 0) {
        std::wstring announcement = L"URL: " + std::wstring(url);
        Speak(announcement, true);
    } else {
        Speak(L"URL bar is empty", true);
    }
}

void ToggleTTS()
{
    g_ttsEnabled = !g_ttsEnabled;
    
    if (g_ttsEnabled) {
        Speak(L"Text to speech enabled", true);
    } else {
        StopSpeaking();
        // Can't announce it's disabled because TTS is disabled!
        MessageBoxW(g_hWnd, L"Text-to-Speech Disabled", L"TTS", MB_OK | MB_ICONINFORMATION);
    }
}

// Forward declare Whisper processing
void ProcessWhisperAudio();

void StartVoiceCommand()
{
    if (!g_whisper_ctx) {
        MessageBoxW(g_hWnd, L"Whisper model not loaded.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }
    
    g_voiceCommandActive = true;
    
    if (g_ttsEnabled) {
        Speak(L"Listening for command...", true);
    }
    
    // Change button color or text to indicate active state
    SetWindowTextW(g_hVoiceButton, L"\U0001F534"); // Red circle to show recording
}

void StopVoiceCommand()
{
    g_voiceCommandActive = false;
    
    if (g_ttsEnabled) {
        Speak(L"Command listening cancelled.", true);
    }
    
    // Restore button
    SetWindowTextW(g_hVoiceButton, L"\U0001F3A4");
}

// Minimal placeholder WASAPI + Whisper processing thread
void ProcessWhisperAudio()
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    
    ComPtr<IMMDeviceEnumerator> pEnumerator;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator));
    if (FAILED(hr)) { CoUninitialize(); return; }

    ComPtr<IMMDevice> pDevice;
    hr = pEnumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &pDevice);
    if (FAILED(hr)) { CoUninitialize(); return; }

    ComPtr<IAudioClient> pAudioClient;
    hr = pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, NULL, (void**)&pAudioClient);
    if (FAILED(hr)) { CoUninitialize(); return; }

    WAVEFORMATEX wfx = {};
    wfx.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = 16000;
    wfx.wBitsPerSample = 32;
    wfx.nBlockAlign = (wfx.nChannels * wfx.wBitsPerSample) / 8;
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
    wfx.cbSize = 0;

    hr = pAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 10000000, 0, &wfx, NULL);
    if (FAILED(hr)) { CoUninitialize(); return; }

    ComPtr<IAudioCaptureClient> pCaptureClient;
    hr = pAudioClient->GetService(IID_PPV_ARGS(&pCaptureClient));
    if (FAILED(hr)) { CoUninitialize(); return; }

    hr = pAudioClient->Start();
    if (FAILED(hr)) { CoUninitialize(); return; }

    bool isSpeaking = false;
    int silenceFrames = 0;
    std::vector<float> currentUtterance;

    while (g_continuousListening) {
        Sleep(50); // Poll every 50ms
        
        UINT32 packetLength = 0;
        hr = pCaptureClient->GetNextPacketSize(&packetLength);
        bool hasLoudAudio = false;
        
        while (packetLength != 0) {
            BYTE* pData;
            UINT32 numFramesAvailable;
            DWORD flags;
            hr = pCaptureClient->GetBuffer(&pData, &numFramesAvailable, &flags, NULL, NULL);
            if (SUCCEEDED(hr)) {
                if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT)) {
                    float* pFloatData = (float*)pData;
                    float maxAmplitude = 0.0f;
                    for(UINT32 i=0; i<numFramesAvailable; i++) {
                        float v = abs(pFloatData[i]);
                        if (v > maxAmplitude) maxAmplitude = v;
                    }
                    
                    if (maxAmplitude > 0.008f) {  // Lower Energy threshold to catch quiet voices instantly
                        hasLoudAudio = true;
                    }
                    
                    if (isSpeaking || hasLoudAudio) {
                        currentUtterance.insert(currentUtterance.end(), pFloatData, pFloatData + numFramesAvailable);
                    }
                }
                hr = pCaptureClient->ReleaseBuffer(numFramesAvailable);
            }
            hr = pCaptureClient->GetNextPacketSize(&packetLength);
        }

        if (hasLoudAudio) {
            isSpeaking = true;
            silenceFrames = 0;
            // Visual indicator if active command is waited
            if (g_voiceCommandActive) SetWindowTextW(g_hVoiceButton, L"\U0001F534"); 
        } else if (isSpeaking) {
            silenceFrames++;
            if (silenceFrames > 12) { // ~0.6 seconds of silence (faster response time)
                if (currentUtterance.size() > 16000 * 0.4 && g_whisper_ctx) { // at least 0.4s chunks
                    
                    // Run Whisper STT
                    whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
                    wparams.print_progress = false;
                    wparams.print_special = false;
                    wparams.print_realtime = false;
                    wparams.print_timestamps = false;
                    wparams.language = "en";

                    if (whisper_full(g_whisper_ctx, wparams, currentUtterance.data(), currentUtterance.size()) == 0) {
                        int n_segments = whisper_full_n_segments(g_whisper_ctx);
                        std::wstring full_command = L"";
                        for (int i = 0; i < n_segments; ++i) {
                            const char* text = whisper_full_get_segment_text(g_whisper_ctx, i);
                            if (text) {
                                int len = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
                                if (len > 0) {
                                    std::wstring wstr(len, 0);
                                    MultiByteToWideChar(CP_UTF8, 0, text, -1, &wstr[0], len);
                                    wstr.resize(len - 1); // remove null terminator
                                    full_command += wstr + L" ";
                                }
                            }
                        }
                        if (!full_command.empty()) {
                            // Pass back to main thread via window message
                            PostMessage(g_hWnd, WM_USER + 2, 0, (LPARAM)new std::wstring(full_command));
                        }
                    }
                }
                
                currentUtterance.clear();
                isSpeaking = false;
                silenceFrames = 0;
            }
        }
    }

    pAudioClient->Stop();
    CoUninitialize();
}

void ProcessVoiceCommand(const std::wstring& command)
{
    std::wstring lowerCommand = command;
    std::transform(lowerCommand.begin(), lowerCommand.end(), lowerCommand.begin(), ::tolower);
    
    // Trim trailing punctuation (like periods at the end of the sentence)
    while (!lowerCommand.empty() && iswpunct(lowerCommand.back())) {
        lowerCommand.pop_back();
    }
    
    // Clean up Whisper's conversational punctuation but keep URL characters like dots, slashes, and colons
    lowerCommand.erase(std::remove_if(lowerCommand.begin(), lowerCommand.end(), [](wchar_t c) {
        return (iswpunct(c) && c != L'.' && c != L':' && c != L'-' && c != L'/') || c == L',';
    }), lowerCommand.end());
    
    // Also remove commas manually in case the lambda above missed some specifics
    lowerCommand.erase(std::remove(lowerCommand.begin(), lowerCommand.end(), L','), lowerCommand.end());
    
    // Basic trim
    auto start = lowerCommand.find_first_not_of(L" \t");
    auto end = lowerCommand.find_last_not_of(L" \t");
    if (start != std::wstring::npos && end != std::wstring::npos) {
        lowerCommand = lowerCommand.substr(start, end - start + 1);
    }

    // Global overrides that don't need wake word (if reading)
    // Extremely useful to interrupt reading immediately
    if (lowerCommand.find(L"stop reading") != std::wstring::npos || 
        lowerCommand.find(L"stop speaking") != std::wstring::npos ||
        lowerCommand.find(L"shut up") != std::wstring::npos ||
        lowerCommand.find(L"quiet") != std::wstring::npos) {
        StopSpeaking();
        return;
    }
    
    // Wake phrase detection
    bool hasWakePhrase = false;
    std::vector<std::wstring> wakePhrases = { L"hey browser", L"ok browser", L"okay browser", L"ease web", L"hey ease web", L"easeweb", L"hey easeweb", L"hi browser", L"hello browser", L"ok easeweb", L"okay easeweb" };
    size_t wakePos = std::wstring::npos;
    std::wstring matchedPhrase = L"";
    
    for (const auto& phrase : wakePhrases) {
        wakePos = lowerCommand.find(phrase);
        if (wakePos != std::wstring::npos) {
            hasWakePhrase = true;
            matchedPhrase = phrase;
            break;
        }
    }

    if (hasWakePhrase) {
        // Trim the wake phrase from the command
        lowerCommand = lowerCommand.substr(wakePos + matchedPhrase.length());
    }

    // If not manually triggered and no wake phrase, ignore the ambient speech
    if (!g_voiceCommandActive && !hasWakePhrase) {
        return; 
    }
    
    // If command is totally empty after trimming wake phrase, just announce readiness
    auto postStart = lowerCommand.find_first_not_of(L" \t.,;!?\n\r");
    if (postStart == std::wstring::npos && !g_voiceCommandActive) {
        if (g_ttsEnabled) Speak(L"I am listening.", true);
        g_voiceCommandActive = true; 
        SetWindowTextW(g_hVoiceButton, L"\U0001F534"); // Indicate we are listening
        return;
    }

    // A command is being processed, turn off the active listener so it goes back to sleep mode
    if (g_voiceCommandActive) {
        g_voiceCommandActive = false;
        SetWindowTextW(g_hVoiceButton, L"\U0001F3A4"); // Reset Mic button UI
    }

    if (!g_groqApiKey.empty()) {
        // AI MODE (Groq Llama 3)
        std::thread([lowerCommand]() {
            HINTERNET hSession = WinHttpOpen(L"Easeweb/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSession) {
                HINTERNET hConnect = WinHttpConnect(hSession, L"api.groq.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
                if (hConnect) {
                    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", L"/openai/v1/chat/completions", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
                    if (hRequest) {
                        std::wstring headers = L"Content-Type: application/json\r\nAuthorization: Bearer " + g_groqApiKey + L"\r\n";
                        
                        std::string prompt = "You are a web browser AI assistant. The user said: '" ;
                        
                        // Convert to narrow manually
                        int size = WideCharToMultiByte(CP_UTF8, 0, lowerCommand.c_str(), (int)lowerCommand.length(), NULL, 0, NULL, NULL);
                        std::string nCommand(size, 0);
                        WideCharToMultiByte(CP_UTF8, 0, lowerCommand.c_str(), (int)lowerCommand.length(), &nCommand[0], size, NULL, NULL);
                        
                        // Strip pesky quote chars from users voice for valid JSON
                        nCommand.erase(std::remove(nCommand.begin(), nCommand.end(), '\"'), nCommand.end());
                        nCommand.erase(std::remove(nCommand.begin(), nCommand.end(), '\n'), nCommand.end());
                        nCommand.erase(std::remove(nCommand.begin(), nCommand.end(), '\r'), nCommand.end());
                        nCommand.erase(std::remove(nCommand.begin(), nCommand.end(), '\t'), nCommand.end());
                        nCommand.erase(std::remove(nCommand.begin(), nCommand.end(), '\\'), nCommand.end());
                        
                        prompt += nCommand + "'. Determine the user's intent. Output ONLY raw JSON matching one of these structures with no markdown formatting: {\"action\": \"navigate\", \"url\": \"https://example.com\"} or {\"action\": \"read\"} or {\"action\": \"back\"} or {\"action\": \"forward\"} or {\"action\": \"home\"} or {\"action\": \"reload\"} or {\"action\": \"search\", \"query\": \"their search query\"}.";
                        
                        std::string jsonBody = "{\"model\": \"llama-3.1-8b-instant\", \"messages\": [{\"role\": \"user\", \"content\": \"" + prompt + "\"}]}";

                        if (WinHttpSendRequest(hRequest, headers.c_str(), -1, (LPVOID)jsonBody.c_str(), jsonBody.length(), jsonBody.length(), 0)) {
                            if (WinHttpReceiveResponse(hRequest, NULL)) {
                                std::string fullResponse = "";
                                DWORD dwSize = 0;
                                DWORD dwDownloaded = 0;
                                do {
                                    WinHttpQueryDataAvailable(hRequest, &dwSize);
                                    if (dwSize == 0) break;
                                    char* pszOutBuffer = new char[dwSize + 1];
                                    ZeroMemory(pszOutBuffer, dwSize + 1);
                                    if (WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded)) {
                                        fullResponse += pszOutBuffer;
                                    }
                                    delete[] pszOutBuffer;
                                } while (dwSize > 0);

                                OutputDebugStringA("Groq API Response:\n");
                                OutputDebugStringA(fullResponse.c_str());
                                OutputDebugStringA("\n");

                                // Also write to file so we can debug without a debugger!
                                FILE* fp = nullptr;
                                fopen_s(&fp, "groq_debug_log.txt", "a");
                                if (fp) {
                                    fprintf(fp, "========== GROQ RESPONSE ==========\n%s\n=========================\n", fullResponse.c_str());
                                    fclose(fp);
                                }

                                // Find 'content' and pass back to main thread
                                size_t contentPos = fullResponse.find("\"content\":\"");
                                if (contentPos != std::string::npos) {
                                    contentPos += 11; // shift past "content":"
                                    size_t endPos = contentPos;
                                    while ((endPos = fullResponse.find("\"", endPos)) != std::string::npos) {
                                        int backslashCount = 0;
                                        for (int i = (int)endPos - 1; i >= 0 && fullResponse[i] == '\\'; --i) backslashCount++;
                                        if (backslashCount % 2 == 0) break;
                                        endPos++;
                                    }
                                    if (endPos != std::string::npos) {
                                        std::string resultJson = fullResponse.substr(contentPos, endPos - contentPos);
                                        
                                        // un-escape quotes in json returned
                                        size_t quotePos = 0;
                                        while ((quotePos = resultJson.find("\\\"", quotePos)) != std::string::npos) {
                                            resultJson.replace(quotePos, 2, "\"");
                                            quotePos++;
                                        }

                                        // NEW: Un-escape \n to actual newlines just in case they matter for parsing logic
                                        size_t nlPos = 0;
                                        while ((nlPos = resultJson.find("\\n", nlPos)) != std::string::npos) {
                                            resultJson.replace(nlPos, 2, "\n");
                                            nlPos++;
                                        }

                                        FILE* fpp = nullptr;
                                        fopen_s(&fpp, "groq_debug_log.txt", "a");
                                        if (fpp) {
                                            fprintf(fpp, "========== EXTRACTED RESULT ==========\n%s\n=========================\n", resultJson.c_str());
                                            fclose(fpp);
                                        }

                                        int wSize = MultiByteToWideChar(CP_UTF8, 0, resultJson.c_str(), (int)resultJson.length(), NULL, 0);
                                        std::wstring wResultJson(wSize, 0);
                                        MultiByteToWideChar(CP_UTF8, 0, resultJson.c_str(), (int)resultJson.length(), &wResultJson[0], wSize);
                                        
                                        PostMessage(g_hWnd, WM_USER + 3, 0, (LPARAM)new std::wstring(wResultJson));
                                    } else {
                                        OutputDebugStringA("Error: Could not find closing quote for content!\n");
                                    }
                                } else {
                                    OutputDebugStringA("Error: Could not find \"content\":\" in Groq response!\n");
                                }
                            }
                        }
                        WinHttpCloseHandle(hRequest);
                    }
                    WinHttpCloseHandle(hConnect);
                }
                WinHttpCloseHandle(hSession);
            }
        }).detach();
        return; // Fast exit!
    }
    
    // ==========================================
    // FALLBACK: Rules-Based Legacy Processing (if no Groq Key provided)
    // ==========================================
    
    // 1. Natural Language Navigation: "Go to [website]" or "Open [website]"
    size_t navPos = std::wstring::npos;
    size_t offset = 0;
    
    if ((navPos = lowerCommand.find(L"go to ")) != std::wstring::npos) { offset = 6; }
    else if ((navPos = lowerCommand.find(L"open ")) != std::wstring::npos) { offset = 5; }
    else if ((navPos = lowerCommand.find(L"navigate to ")) != std::wstring::npos) { offset = 12; }
    
    if (navPos != std::wstring::npos) {
        std::wstring query = lowerCommand.substr(navPos + offset);
        
        if (!query.empty()) {
            std::wstring url = query;
            // Remove spaces from whisper domain guesses (e.g. "youtube . com" -> "youtube.com")
            url.erase(std::remove_if(url.begin(), url.end(), iswspace), url.end());
            
            // If there's no domain suffix, make it a Google search!
            if (url.find(L"dotcom") != std::wstring::npos) { // Common whisper oddity
                size_t dc = url.find(L"dotcom");
                url.replace(dc, 6, L".com");
            }
            
            if (url.find(L".") == std::wstring::npos) {
                // If it's a single word (no spaces in the original query), assume it's a website and append .com
                if (query.find(L" ") == std::wstring::npos && query.length() > 0) {
                    url += L".com";
                    if (g_ttsEnabled) Speak(L"Opening " + query, true);
                    NavigateToUrl(url);
                    return;
                } else {
                    // Otherwise, search it in Google!
                    std::wstring searchUrl = L"https://www.google.com/search?q=";
                    // Replace spaces with + for the query
                    std::wstring searchString = query;
                    std::replace(searchString.begin(), searchString.end(), L' ', L'+');
                    searchUrl += searchString;
                    
                    if (g_ttsEnabled) Speak(L"Searching for " + query, true);
                    NavigateToUrl(searchUrl);
                    return;
                }
            } else {
                if (g_ttsEnabled) Speak(L"Opening " + query, true);
                NavigateToUrl(url);
                return;
            }
        }
    }

    // 2. Standard Browser Commands
    if (lowerCommand.find(L"back") != std::wstring::npos) {
        if (g_webview) {
            g_webview->GoBack();
            if (g_ttsEnabled) Speak(L"Going back", true);
        }
    }
    else if (lowerCommand.find(L"forward") != std::wstring::npos) {
        if (g_webview) {
            g_webview->GoForward();
            if (g_ttsEnabled) Speak(L"Going forward", true);
        }
    }
    else if (lowerCommand.find(L"home") != std::wstring::npos) {
        ShowLandingPage();
        if (g_ttsEnabled) Speak(L"Going home", true);
    }
    else if (lowerCommand.find(L"reload") != std::wstring::npos || lowerCommand.find(L"refresh") != std::wstring::npos) {
        if (g_webview) {
            g_webview->Reload();
            if (g_ttsEnabled) Speak(L"Reloading page", true);
        }
    }
    else if (lowerCommand.find(L"bookmark") != std::wstring::npos) {
        if (!g_currentUrl.empty() && g_currentUrl.find(L"data:text/html") == std::wstring::npos) {
            LPWSTR title;
            if (g_webview && SUCCEEDED(g_webview->get_DocumentTitle(&title))) {
                AddBookmark(g_currentUrl, title ? title : L"Untitled");
                if (g_ttsEnabled) Speak(L"Bookmark added", true);
                if (title) CoTaskMemFree(title);
            }
        }
    }
    else if (lowerCommand.find(L"history") != std::wstring::npos) {
        ShowHistoryDialog();
        if (g_ttsEnabled) Speak(L"Showing history", true);
    }
    else if (lowerCommand.find(L"read") != std::wstring::npos || lowerCommand.find(L"read page") != std::wstring::npos) {
        ReadCurrentPage();
    }
    else if (lowerCommand.find(L"stop") != std::wstring::npos || lowerCommand.find(L"shut up") != std::wstring::npos) {
        StopVoiceCommand();
        StopSpeaking();
    }
    else if (lowerCommand.find(L"help") != std::wstring::npos) {
        ReadHelp();
    }
    else {
        // Since Whisper transcribes *everything*, unhandled text isn't necessarily a failure, 
        // but we can offer a helpful nudge if it's very short.
        if (g_ttsEnabled && lowerCommand.length() > 2) {
            Speak(L"I heard: " + lowerCommand + L". Say help for commands.", true);
        }
    }
}

void ReadHelp()
{
    std::wstring helpText = L"Easeweb Accessibility Help. "
        L"Keyboard shortcuts: "
        L"Control R: Read current page. "
        L"Control T: Toggle text to speech. "
        L"Control U: Read URL. "
        L"Control Shift V: Start or stop voice commands. "
        L"Control H: Read this help. "
        L"Voice commands: You can say 'go to google dot com', or 'open wikipedia'. "
        L"Other commands include: back, forward, home, reload, bookmark, history, read page, stop, or help. "
        L"Click the microphone button to activate voice commands.";
    
    Speak(helpText, true);
    
    // Also show a message box
    MessageBoxW(g_hWnd, 
        L"Accessibility Features:\n\n"
        L"Keyboard Shortcuts:\n"
        L"  Ctrl+R - Read current page\n"
        L"  Ctrl+T - Toggle Text-to-Speech\n"
        L"  Ctrl+U - Read URL\n"
        L"  Ctrl+Shift+V - Voice Commands\n"
        L"  Ctrl+H - Help\n\n"
        L"Voice Commands:\n"
        L"  back, forward, home, reload\n"
        L"  bookmark, history, read, stop, help\n\n"
        L"Buttons:\n"
        L"  Speaker icon - Toggle TTS\n"
        L"  Microphone icon - Voice Commands",
        L"Accessibility Help", MB_OK | MB_ICONINFORMATION);
}

void ExecuteAIAssistantAction(const std::wstring& actionJson)
{
    // Debug: Uncomment this to see what the AI API actually responded with
    MessageBoxW(g_hWnd, actionJson.c_str(), L"AI Response Debug", MB_OK);

    // Minimal JSON parse
    std::wstring lowerJson = actionJson;
    std::transform(lowerJson.begin(), lowerJson.end(), lowerJson.begin(), ::tolower);
    
    if (lowerJson.find(L"\"action\"") != std::wstring::npos) {
        if (lowerJson.find(L"navigate") != std::wstring::npos) {
            size_t urlPos = actionJson.find(L"\"url\"");
            if (urlPos != std::wstring::npos) {
                size_t p1 = actionJson.find(L"\"", urlPos + 5);
                if (p1 != std::wstring::npos) {
                    p1++;
                    size_t p2 = actionJson.find(L"\"", p1);
                    if (p2 != std::wstring::npos) {
                        std::wstring url = actionJson.substr(p1, p2 - p1);
                        Speak(L"Navigating to " + url, true);
                        NavigateToUrl(url);
                        return;
                    }
                }
            }
        }
        else if (lowerJson.find(L"read") != std::wstring::npos) {
            SendMessageW(g_hWnd, WM_COMMAND, 1004, 0); // Control R
            return;
        }
        else if (lowerJson.find(L"back") != std::wstring::npos) {
            SendMessageW(g_hWnd, WM_COMMAND, 4, 0);
            return;
        }
        else if (lowerJson.find(L"forward") != std::wstring::npos) {
            SendMessageW(g_hWnd, WM_COMMAND, 5, 0);
            return;
        }
        else if (lowerJson.find(L"home") != std::wstring::npos) {
            SendMessageW(g_hWnd, WM_COMMAND, 6, 0);
            return;
        }
        else if (lowerJson.find(L"reload") != std::wstring::npos) {
            SendMessageW(g_hWnd, WM_COMMAND, 7, 0);
            return;
        }
        else if (lowerJson.find(L"search") != std::wstring::npos) {
            size_t queryPos = actionJson.find(L"\"query\"");
            if (queryPos != std::wstring::npos) {
                size_t p1 = actionJson.find(L"\"", queryPos + 7);
                if (p1 != std::wstring::npos) {
                    p1++;
                    size_t p2 = actionJson.find(L"\"", p1);
                    if (p2 != std::wstring::npos) {
                        std::wstring query = actionJson.substr(p1, p2 - p1);
                        Speak(L"Searching for " + query, true);
                        
                        // URLEncode naive
                        std::wstring encoded = query;
                        size_t start_pos = 0;
                        while((start_pos = encoded.find(L" ", start_pos)) != std::wstring::npos) {
                            encoded.replace(start_pos, 1, L"+");
                            start_pos += 1;
                        }
                        
                        NavigateToUrl(L"https://duckduckgo.com/?q=" + encoded);
                        return;
                    }
                }
            }
        }
    }
    
    Speak(L"I didn't understand that.", true);
}