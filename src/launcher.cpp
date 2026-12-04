// UMBRELLA Launcher - standalone Win32 UI (no additional dependencies)
// Keeps the existing project layout and executable paths.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace {
constexpr wchar_t kClassName[] = L"UmbrellaLauncherWindow";
constexpr int kTimerId = 1;
constexpr COLORREF kBg = RGB(12, 14, 18);
constexpr COLORREF kPanel = RGB(22, 25, 31);
constexpr COLORREF kPanel2 = RGB(28, 31, 38);
constexpr COLORREF kRed = RGB(235, 55, 62);
constexpr COLORREF kText = RGB(240, 242, 246);
constexpr COLORREF kMuted = RGB(151, 158, 170);
constexpr COLORREF kGreen = RGB(83, 196, 119);
constexpr COLORREF kYellow = RGB(235, 185, 65);

HWND g_hwnd = nullptr;
bool g_dotaRunning = false;
bool g_gsiListening = false;

bool IsProcessRunning(const wchar_t* processName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName) == 0) {
                found = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

bool IsGsiListening() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        WSACleanup();
        return false;
    }
    DWORD timeout = 250;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(3000);
    const bool connected = connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0;
    closesocket(sock);
    WSACleanup();
    return connected;
}

void RefreshStatus() {
    g_dotaRunning = IsProcessRunning(L"dota2.exe");
    g_gsiListening = IsGsiListening();
    if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE);
}

void Launch(const wchar_t* executable) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    std::wstring command = L"\"";
    command += executable;
    command += L"\"";
    if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    } else {
        MessageBoxW(g_hwnd, L"Не удалось запустить файл. Проверьте, что проект собран и папка build находится рядом с лаунчером.", L"UMBRELLA", MB_OK | MB_ICONWARNING);
    }
}

void FillRound(HDC dc, const RECT& r, COLORREF color, int radius = 12) {
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, nullptr);
    LineTo(dc, x2, y2);
    SelectObject(dc, old);
    DeleteObject(pen);
}

void DrawTextAt(HDC dc, const wchar_t* text, int x, int y, int size, COLORREF color, int weight = FW_NORMAL) {
    HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, text, static_cast<int>(wcslen(text)));
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void DrawButton(HDC dc, RECT r, const wchar_t* label, bool primary = false) {
    FillRound(dc, r, primary ? kRed : kPanel2, 10);
    DrawTextAt(dc, label, r.left + 18, r.top + 13, 15, kText, FW_SEMIBOLD);
}

void DrawCard(HDC dc, RECT r) {
    FillRound(dc, r, kPanel, 13);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(43, 48, 57));
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, 13, 13);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void Paint(HDC dc, const RECT& client) {
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    HBRUSH bg = CreateSolidBrush(kBg);
    FillRect(dc, &client, bg);
    DeleteObject(bg);

    // Header
    DrawTextAt(dc, L"UMBRELLA", 30, 24, 27, kText, FW_BOLD);
    DrawTextAt(dc, L"DOTA 2 COMPANION", 32, 57, 10, kMuted, FW_SEMIBOLD);
    DrawTextAt(dc, L"v0.1.0", width - 92, 34, 12, kMuted);
    Line(dc, 28, 82, width - 28, 82, RGB(42, 47, 56));

    DrawTextAt(dc, L"Панель управления", 30, 105, 23, kText, FW_SEMIBOLD);
    DrawTextAt(dc, L"Состояние приложения и локального подключения", 32, 137, 13, kMuted);

    // Status cards
    RECT dotaCard{ 30, 174, width / 2 - 10, 244 };
    RECT gsiCard{ width / 2 + 10, 174, width - 30, 244 };
    DrawCard(dc, dotaCard);
    DrawCard(dc, gsiCard);
    FillRound(dc, RECT{ dotaCard.left + 18, dotaCard.top + 23, dotaCard.left + 28, dotaCard.top + 33 }, g_dotaRunning ? kGreen : kRed, 8);
    DrawTextAt(dc, L"DOTA 2", dotaCard.left + 42, dotaCard.top + 13, 12, kMuted, FW_SEMIBOLD);
    DrawTextAt(dc, g_dotaRunning ? L"Обнаружена" : L"Не запущена", dotaCard.left + 42, dotaCard.top + 34, 17, g_dotaRunning ? kGreen : kMuted, FW_SEMIBOLD);
    FillRound(dc, RECT{ gsiCard.left + 18, gsiCard.top + 23, gsiCard.left + 28, gsiCard.top + 33 }, g_gsiListening ? kGreen : kYellow, 8);
    DrawTextAt(dc, L"GAME STATE INTEGRATION", gsiCard.left + 42, gsiCard.top + 13, 12, kMuted, FW_SEMIBOLD);
    DrawTextAt(dc, g_gsiListening ? L"Подключено · localhost:3000" : L"Ожидание · localhost:3000", gsiCard.left + 42, gsiCard.top + 34, 16, g_gsiListening ? kGreen : kYellow, FW_SEMIBOLD);

    // Main action panel
    RECT mainCard{ 30, 264, width - 30, 430 };
    DrawCard(dc, mainCard);
    DrawTextAt(dc, L"Быстрый запуск", 52, 286, 18, kText, FW_SEMIBOLD);
    DrawTextAt(dc, L"Запускайте компоненты проекта и открывайте настройки.", 52, 316, 13, kMuted);
    DrawButton(dc, RECT{ 52, 355, 250, 405 }, L"Запустить GSI", true);
    DrawButton(dc, RECT{ 266, 355, 464, 405 }, L"Открыть меню");
    DrawButton(dc, RECT{ 480, 355, 690, 405 }, L"Папка конфигурации");

    // Footer cards
    const int footerY = 450;
    RECT info{ 30, footerY, width - 30, height - 54 };
    DrawCard(dc, info);
    DrawTextAt(dc, L"БЫСТРЫЕ ССЫЛКИ", 52, footerY + 18, 11, kMuted, FW_SEMIBOLD);
    DrawTextAt(dc, L"Dota 2 Minify", 52, footerY + 47, 14, kText, FW_SEMIBOLD);
    DrawTextAt(dc, L"Dota 2 Mod Manager", 220, footerY + 47, 14, kText, FW_SEMIBOLD);
    DrawTextAt(dc, L"Статус обновляется автоматически", width - 275, footerY + 48, 12, kMuted);

    Line(dc, 30, height - 35, width - 30, height - 35, RGB(42, 47, 56));
    DrawTextAt(dc, L"UMBRELLA  ·  Windows desktop", 32, height - 25, 10, kMuted);
    DrawTextAt(dc, L"Локальная панель управления", width - 220, height - 25, 10, kMuted);
}

void OpenConfigFolder() {
    ShellExecuteW(nullptr, L"open", L"gsi", nullptr, nullptr, SW_SHOWNORMAL);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        g_hwnd = hwnd;
        SetTimer(hwnd, kTimerId, 2000, nullptr);
        RefreshStatus();
        return 0;
    case WM_TIMER:
        if (wParam == kTimerId) RefreshStatus();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT client{};
        GetClientRect(hwnd, &client);
        Paint(dc, client);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONUP: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        if (y >= 355 && y <= 405) {
            if (x >= 52 && x <= 250) Launch(L"build\\Release\\umbrella_gsi.exe");
            else if (x >= 266 && x <= 464) Launch(L"build\\Release\\umbrella_preview.exe");
            else if (x >= 480 && x <= 690) OpenConfigFolder();
        } else if (y >= 497 && y <= 530) {
            if (x >= 52 && x <= 190) ShellExecuteW(nullptr, L"open", L"https://github.com/Egezenn/dota2-minify", nullptr, nullptr, SW_SHOWNORMAL);
            else if (x >= 220 && x <= 420) ShellExecuteW(nullptr, L"open", L"https://github.com/dota2modmanager/dota2-mod-manager", nullptr, nullptr, SW_SHOWNORMAL);
        }
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, kTimerId);
        g_hwnd = nullptr;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(GetModuleHandleW(nullptr), IDC_ARROW); // ИСПРАВЛЕНО
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) return 1;

    RECT bounds{ 0, 0, 920, 620 };
    AdjustWindowRect(&bounds, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    HWND hwnd = CreateWindowExW(0, kClassName, L"UMBRELLA Launcher", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top,
        GetModuleHandleW(nullptr), nullptr, instance, nullptr); // ИСПРАВЛЕНО
    if (!hwnd) return 1;
    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    UnregisterClassW(kClassName, instance);
    return static_cast<int>(message.wParam);
}
