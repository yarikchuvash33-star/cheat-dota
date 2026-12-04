##include <windows.h>
#include <string>
#include <shellapi.h>
#include <winsock2.h>
#include <TlHelp32.h> // ИСПРАВЛЕНО: добавлен инклюд для снимков процессов

#pragma comment(lib, "shellapi.lib")
#pragma comment(lib, "ws2_32.lib")

static HWND g_status = nullptr;
static HWND g_dota_status = nullptr;

static bool IsProcessRunning(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{ sizeof(pe) };
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, name) == 0) { found = true; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static void Launch(const wchar_t* exe) {
    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    std::wstring cmd = exe;
    if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

static void UpdateStatus() {
    bool dota = IsProcessRunning(L"dota2.exe");
    SetWindowTextW(g_dota_status, dota ? L"dota2: running" : L"dota2: not found");

    WSADATA wsa{};
    WSAStartup(MAKEWORD(2,2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(3000);
    bool gsi = connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
    closesocket(s);
    WSACleanup();
    SetWindowTextW(g_status, gsi ? L"gsi: listening on :3000" : L"gsi: not running");
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowW(L"STATIC", L"umbrella launcher", WS_CHILD | WS_VISIBLE, 16, 12, 300, 20, hWnd, nullptr, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Start GSI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 44, 140, 30, hWnd, (HMENU)1, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Open Menu", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 164, 44, 140, 30, hWnd, (HMENU)2, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Open config folder", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 82, 288, 30, hWnd, (HMENU)3, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"dota2-minify", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 16, 120, 140, 28, hWnd, (HMENU)10, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"dota2-mod-manager", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 164, 120, 140, 28, hWnd, (HMENU)11, nullptr, nullptr);

        g_dota_status = CreateWindowW(L"STATIC", L"dota2: ...", WS_CHILD | WS_VISIBLE, 16, 160, 288, 20, hWnd, nullptr, nullptr, nullptr);
        g_status = CreateWindowW(L"STATIC", L"gsi: ...", WS_CHILD | WS_VISIBLE, 16, 182, 288, 20, hWnd, nullptr, nullptr, nullptr);

        SetTimer(hWnd, 1, 1000, nullptr);
        UpdateStatus();
        return 0;
    }
    case WM_TIMER: UpdateStatus(); return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1: Launch(L"build\\Release\\umbrella_gsi.exe"); break;
        case 2: Launch(L"build\\Release\\umbrella_preview.exe"); break;
        case 3: ShellExecuteW(nullptr, L"open", L"gsi", nullptr, nullptr, SW_SHOW); break;
        case 10: ShellExecuteW(nullptr, L"open", L"https://github.com/Egezenn/dota2-minify", nullptr, nullptr, SW_SHOW); break;
        case 11: ShellExecuteW(nullptr, L"open", L"https://github.com/dota2modmanager/dota2-mod-manager", nullptr, nullptr, SW_SHOW); break;
        }
        return 0;
    case WM_DESTROY: KillTimer(hWnd, 1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, WndProc, 0, 0, hInst, nullptr, nullptr, nullptr, nullptr, L"UmbrellaLauncher", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"umbrella launcher", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 300, 300, 340, 250, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    UnregisterClassW(wc.lpszClassName, hInst);
    return 0;
}include <windows.h>
#include <string>
#include <shellapi.h>
#include <winsock2.h>

#pragma comment(lib, "shellapi.lib")
#pragma comment(lib, "ws2_32.lib")
