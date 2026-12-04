#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

// Объявление функции для MSVC
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_ctx = nullptr;
static IDXGISwapChain* g_swap = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static bool g_running = true;

static const ImVec4 kBg     = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);
static const ImVec4 kPanel  = ImVec4(0.09f, 0.09f, 0.12f, 1.00f);
static const ImVec4 kAccent = ImVec4(0.85f, 0.12f, 0.18f, 1.00f);
static const ImVec4 kText   = ImVec4(0.90f, 0.90f, 0.92f, 1.00f);
static const ImVec4 kMuted  = ImVec4(0.55f, 0.55f, 0.60f, 1.00f);

static void ApplyStyle() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = s.FrameRounding = s.GrabRounding = s.TabRounding = 4.0f;
    s.WindowPadding = ImVec2(12, 12); s.FramePadding = ImVec2(8, 4); s.ItemSpacing = ImVec2(8, 6);
    s.WindowBorderSize = s.FrameBorderSize = 0.0f;
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = kBg; c[ImGuiCol_ChildBg] = kPanel; c[ImGuiCol_PopupBg] = kPanel;
    c[ImGuiCol_Border] = ImVec4(0.20f, 0.20f, 0.24f, 1.00f); c[ImGuiCol_Text] = kText; c[ImGuiCol_TextDisabled] = kMuted;
    c[ImGuiCol_Button] = ImVec4(0.14f, 0.14f, 0.18f, 1.00f); c[ImGuiCol_ButtonHovered] = kAccent; c[ImGuiCol_ButtonActive] = ImVec4(0.65f, 0.08f, 0.12f, 1.00f);
    c[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.14f, 0.18f, 1.00f); c[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.26f, 1.00f); c[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.26f, 0.32f, 1.00f);
    c[ImGuiCol_CheckMark] = kAccent; c[ImGuiCol_SliderGrab] = kAccent; c[ImGuiCol_SliderGrabActive] = ImVec4(0.95f, 0.20f, 0.25f, 1.00f);
    c[ImGuiCol_Tab] = ImVec4(0.10f, 0.10f, 0.13f, 1.00f); c[ImGuiCol_TabHovered] = kAccent; c[ImGuiCol_TabActive] = ImVec4(0.55f, 0.08f, 0.12f, 1.00f);
    c[ImGuiCol_Header] = ImVec4(0.14f, 0.14f, 0.18f, 1.00f); c[ImGuiCol_HeaderHovered] = kAccent; c[ImGuiCol_HeaderActive] = ImVec4(0.65f, 0.08f, 0.12f, 1.00f);
}

static void DrawMenu() {
    ImGui::SetNextWindowSize(ImVec2(520, 480), ImGuiCond_FirstUseEver);
    ImGui::Begin("umbrella##main", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);
    ImGui::TextColored(kAccent, "UMBRELLA"); ImGui::SameLine(); ImGui::TextDisabled("// dota2 overlay");
    ImGui::SameLine(ImGui::GetWindowWidth() - 150); ImGui::TextDisabled("insert to toggle");
    ImGui::Separator();

    if (ImGui::BeginTabBar("##tabs")) {
        if (ImGui::BeginTabItem("visuals")) {
            static bool esp = false, boxes = true, names = false, hp = false;
            static float dist = 2500.f;
            ImGui::TextDisabled("esp"); ImGui::Separator();
            ImGui::Checkbox("enable esp", &esp); ImGui::Checkbox("boxes", &boxes);
            ImGui::Checkbox("names", &names); ImGui::Checkbox("health bars", &hp);
            ImGui::SliderFloat("max distance", &dist, 500.f, 5000.f, "%.0f");
            ImGui::Spacing(); ImGui::TextDisabled("roshan"); ImGui::Separator();
            static bool roshan = true; ImGui::Checkbox("roshan hp", &roshan);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("scripts")) {
            static bool dodge = false, hex = false, armlet = false, lotus = false;
            static int dodge_mode = 0; static float armlet_hp = 55.f;
            ImGui::TextDisabled("autocast (gsi)"); ImGui::Separator();
            ImGui::Checkbox("auto dodge", &dodge); ImGui::Combo("dodge mode", &dodge_mode, "instant\0prediction\0");
            ImGui::Checkbox("auto hex", &hex); ImGui::Checkbox("auto lotus", &lotus);
            ImGui::Checkbox("huskar armlet", &armlet); ImGui::SliderFloat("armlet hp %", &armlet_hp, 20.f, 80.f, "%.0f");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("items")) {
            static bool phase = false, pt = false, armlet = false, soul = false, wand = false;
            static float phase_hp = 40.f, armlet_hp = 55.f, soul_mp = 30.f; static int wand_charges = 10;
            ImGui::TextDisabled("autocast items"); ImGui::Separator();
            ImGui::Checkbox("phase boots", &phase); ImGui::SliderFloat("phase hp %", &phase_hp, 10.f, 80.f, "%.0f");
            ImGui::Checkbox("power treads", &pt); static int pt_attr = 0; ImGui::Combo("pt attribute", &pt_attr, "strength\0agility\0intelligence\0");
            ImGui::Checkbox("armlet", &armlet); ImGui::SliderFloat("armlet hp %", &armlet_hp, 20.f, 80.f, "%.0f");
            ImGui::Checkbox("soul ring", &soul); ImGui::SliderFloat("soul ring mana %", &soul_mp, 10.f, 60.f, "%.0f");
            ImGui::Checkbox("magic wand", &wand); ImGui::SliderInt("wand charges", &wand_charges, 1, 15);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("misc")) {
            static float camera = 1200.f, fov = 90.f;
            ImGui::TextDisabled("camera"); ImGui::Separator();
            ImGui::SliderFloat("distance", &camera, 800.f, 2500.f, "%.0f");
            ImGui::SliderFloat("fov", &fov, 60.f, 120.f, "%.0f");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Separator(); ImGui::TextDisabled("build: preview | esp off | gsi: disconnected");
    ImGui::End();
}

static bool CreateDeviceD3D(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60; sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL got;
    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_device, &got, &g_ctx) != S_OK) return false;
    ID3D11Texture2D* back = nullptr; g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    if (back) { g_device->CreateRenderTargetView(back, nullptr, &g_rtv); back->Release(); }
    return true;
}

static void CleanupDeviceD3D() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; } if (g_swap) { g_swap->Release(); g_swap = nullptr; }
    if (g_ctx) { g_ctx->Release(); g_ctx = nullptr; } if (g_device) { g_device->Release(); g_device = nullptr; }
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_SIZE: if (g_device && wParam != SIZE_MINIMIZED) {
        if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
        g_swap->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
        ID3D11Texture2D* back = nullptr; g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
        if (back) { g_device->CreateRenderTargetView(back, nullptr, &g_rtv); back->Release(); }
    } return 0;
    case WM_SYSCOMMAND: if ((wParam & 0xfff0) == SC_KEYMENU) return 0; break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    } return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0, 0, hInst, nullptr, nullptr, nullptr, nullptr, L"UmbrellaPreview", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"umbrella preview", WS_OVERLAPPEDWINDOW, 200, 200, 540, 520, nullptr, nullptr, hInst, nullptr);
    if (!CreateDeviceD3D(hwnd)) { CleanupDeviceD3D(); return 1; }
    ShowWindow(hwnd, SW_SHOWDEFAULT); UpdateWindow(hwnd);
    IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO(); io.IniFilename = nullptr;
    ApplyStyle(); ImGui_ImplWin32_Init(hwnd); ImGui_ImplDX11_Init(g_device, g_ctx);
    MSG msg{};
    while (g_running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessageW(&msg); if (msg.message == WM_QUIT) g_running = false;
        }
        if (!g_running) break;
        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
        static bool menu_on = true; if (ImGui::IsKeyPressed(ImGuiKey_Insert, false)) menu_on = !menu_on;
        if (menu_on) DrawMenu();
        ImGui::Render(); const float clear[4] = { kBg.x, kBg.y, kBg.z, 1.0f };
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr); g_ctx->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData()); g_swap->Present(1, 0);
    }
    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); CleanupDeviceD3D(); DestroyWindow(hwnd); UnregisterClassW(wc.lpszClassName, hInst);
    return 0;
}
